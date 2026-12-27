/*
===========================================================================
beui_crosshair.c - crosshair preview for the settings screen

Draws the crosshair and its decoration exactly as cg_crosshair.c does:
shaders gfx/2d/crosshair%i (0-9) / crosshair_%i, decor_%i, "_r45" when
rotated; size, X/Y offset, opacity (1 - ch_*Opaque), color, and the
reactions of ch_crosshairAction / ch_crosshairDecorAction:
  1 pulse (size from 1 to *ActionScale over *ActionTime)
  2 hidden, appears on hit and fades out over *ActionTime
  4 hit color (*ActionColor)
  8 color by damage: >75 *ActionColor, >50 High, >25 Mid, else Low
cg_crosshairPulse: pulse on item pickup (200 ms, x2) instead of the hit pulse.

Preview custom geometry in memory. Only cgame writes the final masks.

cg_crosshairHealth: the crosshair takes the health color and ignores its own
colors and hit colors, like CG_CrosshairGetColor; the HP stepper picks the
simulated health (cg_healthColorLevels, cg_healthLow/Mid and their colors).

Layout: weapon grid on the left, PIN and simulated events on the right.

Backgrounds: gfx/be_ui/crosshair_bg1 .. crosshair_bg8 (tga/jpg/png, any size,
cropped to the box keeping the aspect); "Plain" (number 1) is a flat two-tone.
The < / > strips over the box edges switch it, the number shows which one.
The choice is kept in ui_xhairPreviewBg.
Not simulated: distance auto scale (needs a target).
===========================================================================
*/

#include "../beui_local.h"
#include "../shared/be_crosshair_px.h"
#include "../shared/be_crosshair_preset.h"

#define BXH_DECOR_PULSE   1
#define BXH_DECOR_SHOW    2
#define BXH_DECOR_COLOR   4
#define BXH_DECOR_DAMAGE  8
#define BXH_NUM_CROSSHAIRS 80
#define BXH_MAX_BG         8

static int bxh_hitTime = -100000;
static int bxh_hitDamage;
static int bxh_pickupTime = -100000;
static int bxh_weapon;          /* 0 general, else index into bxh_weapons */
static int bxh_numBg = -1;      /* background pictures found, -1 not looked yet */
static int bxh_healthStep = 4;  /* index into bxh_healthSteps */
static qhandle_t bxh_bg[BXH_MAX_BG];

static void BXH_FindBackgrounds(void)
{
	int i;

	bxh_numBg = 0;
	for (i = 0; i < BXH_MAX_BG; i++)
	{
		qhandle_t h = trap_R_RegisterShaderNoMip(va("gfx/be_ui/crosshair_bg%d", i + 1));
		if (!h)
		{
			break;
		}
		bxh_bg[bxh_numBg++] = h;
	}
}

/* 0 plain, 1..numBg a picture */
static int BXH_BgIndex(void)
{
	int i;

	if (bxh_numBg < 0)
	{
		BXH_FindBackgrounds();
	}
	i = (int)trap_Cvar_VariableValue("ui_xhairPreviewBg");
	if (i < 0 || i > bxh_numBg)
	{
		i = bxh_numBg ? 1 : 0;
	}
	return i;
}

/* simulated health for cg_crosshairHealth (no armor) */
static const int bxh_healthSteps[] = { 25, 50, 75, 100, 125, 150, 175, 200 };

typedef struct
{
	const char* label;
	const char* cvar;
} bxhWeapon_t;

static const bxhWeapon_t bxh_weapons[] =
{
	{ "All", "cg_drawCrosshair" },
	{ "G",   "cg_drawCrosshairGauntlet" },
	{ "MG",  "cg_drawCrosshairMachinegun" },
	{ "SG",  "cg_drawCrosshairShotgun" },
	{ "GL",  "cg_drawCrosshairGrenadeLauncher" },
	{ "RL",  "cg_drawCrosshairRocketLauncher" },
	{ "LG",  "cg_drawCrosshairLightning" },
	{ "RG",  "cg_drawCrosshairRailgun" },
	{ "PG",  "cg_drawCrosshairPlasmagun" },
	{ "BFG", "cg_drawCrosshairBFG" },
};

static float BXH_Value(const char* cvar)
{
	return trap_Cvar_VariableValue(cvar);
}

static int BXH_Int(const char* cvar)
{
	return (int)trap_Cvar_VariableValue(cvar);
}

/* 1 .. scale over pulseTime after the event, then back to 1 */
static float BXH_Pulse(float pulseTime, float scale, int eventTime)
{
	int time = uis.realtime - eventTime;

	if (time > 0 && time < pulseTime)
	{
		return 1.0f + ((float)time / pulseTime) * (scale - 1.0f);
	}
	return 1.0f;
}

static float BXH_HitVisibility(float visible, float period)
{
	int time = uis.realtime - bxh_hitTime;

	if (time > 0 && time < period)
	{
		return visible - (visible / period) * time;
	}
	return 0.0f;
}

/* color of the crosshair or the decoration ("ch_crosshair" or "ch_crosshairDecor") */
static void BXH_Color(const char* base, int action, float period, vec4_t out)
{
	int    time = uis.realtime - bxh_hitTime;
	vec4_t c;

	BEUI_PreviewColorCvar(va("%sColor", base), out);

	if (action & BXH_DECOR_DAMAGE)
	{
		if (time > 0 && time < (int)period)
		{
			if (bxh_hitDamage > 75)
				BEUI_PreviewColorCvar(va("%sActionColor", base), c);
			else if (bxh_hitDamage > 50)
				BEUI_PreviewColorCvar(va("%sActionColorHigh", base), c);
			else if (bxh_hitDamage > 25)
				BEUI_PreviewColorCvar(va("%sActionColorMid", base), c);
			else
				BEUI_PreviewColorCvar(va("%sActionColorLow", base), c);
			VectorCopy(c, out);
		}
	}
	else if (action & BXH_DECOR_COLOR)
	{
		if (time > 0 && time < period)
		{
			BEUI_PreviewColorCvar(va("%sActionColor", base), c);
			VectorCopy(c, out);
		}
	}
}

/* CG_GetColorForHealth with no armor */
static void BXH_HealthColor(int health, vec4_t out)
{
	Vector4Set(out, 1.0f, 1.0f, 1.0f, 1.0f);
	if (health <= 0)
	{
		VectorClear(out);
		return;
	}
	if (!BXH_Int("cg_healthColorLevels"))
	{
		/* vq3: white, to yellow below 100, to red below 60 */
		if (health < 66)
			out[2] = 0.0f;
		else if (health < 100)
			out[2] = (health - 66) / 33.0f;
		if (health < 30)
			out[1] = 0.0f;
		else if (health <= 60)
			out[1] = (health - 30) / 30.0f;
		return;
	}
	if (health <= BXH_Int("cg_healthLow"))
		BEUI_PreviewColorCvar("cg_healthLowColor", out);
	else if (health >= BXH_Int("cg_healthMid"))
		BEUI_PreviewColorCvar("cg_healthMidColor", out);
	else
		BEUI_PreviewColorCvar("cg_healthColor", out);
	out[3] = 1.0f;
}

static qhandle_t BXH_CrosshairShader(void)
{
	int crosshair;
	qboolean r45 = BXH_Int("ch_crosshair45") ? qtrue : qfalse;

	if (BXH_Int("ch_customCrosshair"))
	{
		return 0;       /* the custom crosshair replaces the selected one, whatever it is */
	}
	crosshair = BXH_Int(bxh_weapons[bxh_weapon].cvar);

	if (crosshair == -1)
	{
		crosshair = BXH_Int("cg_drawCrosshair");
	}
	if (!crosshair || !BXH_Int("cg_drawCrosshair"))
	{
		return 0;
	}
	crosshair %= BXH_NUM_CROSSHAIRS;
	if (crosshair < 0)
	{
		crosshair = -crosshair;
	}
	if (crosshair < 10)
	{
		return trap_R_RegisterShaderNoMip(va("gfx/2d/crosshair%i%s", crosshair, r45 ? "_r45" : ""));
	}
	return trap_R_RegisterShaderNoMip(va("gfx/2d/crosshair_%i%s", crosshair, r45 ? "_r45" : ""));
}

static qhandle_t BXH_DecorShader(void)
{
	int decor = BXH_Int("ch_crosshairDecor");

	if (decor <= 0 || BXH_Int("ch_customCrosshair"))
	{
		return 0;       /* the custom crosshair replaces the old decoration too */
	}
	return trap_R_RegisterShaderNoMip(va("gfx/2d/decor_%i%s", decor, BXH_Int("ch_crosshairDecor45") ? "_r45" : ""));
}

/*
Screen size as cgame (CG_AdjustFrom640_Old) in menu units: height and Y by
vidHeight / 480, X offset by vidWidth / 640, width by vidWidth / 640 too
unless cg_crosshairAspectRatioFix, then like the height. The menu keeps the
aspect (uis.scale), so on a wide screen without the fix the crosshair is
wider here as well.
*/
static float bxh_scaleX;    /* X offset */
static float bxh_scaleY;    /* height, Y offset */
static float bxh_scaleW;    /* width */

static void BXH_UpdateScale(const uikRect_t* box)
{
	float width, height, fit;
	float size = BXH_Value("cg_crosshairSize");
	float s = uis.scale > 0.0f ? uis.scale : 1.0f;

	bxh_scaleX = (uis.glconfig.vidWidth / 640.0f) / s;
	bxh_scaleY = (uis.glconfig.vidHeight / 480.0f) / s;
	if (bxh_scaleX <= 0.0f || bxh_scaleY <= 0.0f)
	{
		bxh_scaleX = bxh_scaleY = 1.0f;
	}
	bxh_scaleW = BXH_Int("cg_crosshairAspectRatioFix") ? bxh_scaleY : bxh_scaleX;

	/* Preserve native size unless the resting reticle would be clipped. */
	if (BXH_Int("ch_crosshairDecor") && BXH_Value("ch_crosshairDecorSize") > size)
		size = BXH_Value("ch_crosshairDecorSize");
	width = size * bxh_scaleW + 2.0f * fabs(BXH_Value("cg_crosshairX")) * bxh_scaleX;
	height = (size + 2.0f * fabs(BXH_Value("cg_crosshairY"))) * bxh_scaleY;
	fit = 1.0f;
	if (width > box->w - 32.0f)
		fit = (box->w - 32.0f) / width;
	if (height * fit > box->h - 4.0f)
		fit = (box->h - 4.0f) / height;
	bxh_scaleX *= fit;
	bxh_scaleY *= fit;
	bxh_scaleW *= fit;
}

static void BXH_DrawPart(qhandle_t shader, float cx, float cy, float size, const vec4_t color)
{
	float w;
	float h;

	if (!shader || size <= 0.0f || color[3] <= 0.0f)
	{
		return;
	}
	w = size * bxh_scaleW;
	h = size * bxh_scaleY;
	UIK_Image(shader, cx - w * 0.5f, cy - h * 0.5f, w, h, color);
}

/* ch_customCrosshair is on: the custom crosshair, for every gun */
static qboolean BXH_IsPixel(void)
{
	return BXH_Int("ch_customCrosshair") != 0;
}

/* Scale the whole mask, including line thickness, around the preview centre. */
static void BXH_DrawPixel(float cx, float cy, float size, const vec4_t color)
{
	static beXhairGeom_t bxGeom;
	beXhairStyle_t style;
	const float* lineColor;
	const float* dotColor;
	vec4_t ownDotColor, outlineColor, dotOutlineColor, c;
	float base = BXH_Value("cg_crosshairSize");
	float pulse = 1.0f;
	float px, py;
	float period, hitTime, fade, passAlpha;
	int pass, i;

	/* as cgame: ch_crosshairAction 2 shows the crosshair after a hit and fades
	   it out over the action time; the lines, the dot and the outlines fade together */
	fade = 1.0f;
	period = BXH_Value("ch_crosshairActionTime");
	hitTime = (float)(uis.realtime - bxh_hitTime);
	if (BXH_Int("ch_crosshairAction") & BXH_DECOR_SHOW)
	{
		fade = (period > 0.0f && hitTime > 0.0f && hitTime < period) ? 1.0f - hitTime / period : 0.0f;
	}
	if (fade <= 0.0f)
	{
		return;
	}

	if (base > 0.0f)
	{
		pulse = size / base;
	}
	style.thickness = BXH_Value("ch_customCrosshairThickness");
	style.dot = BXH_Int("ch_customCrosshairDot");
	style.dotSize = BXH_Value("ch_customCrosshairDotSize");
	style.shape = BE_XhairShape(BXH_Int("ch_customCrosshairShape"), BXH_Int("ch_crosshair45"));
	style.turn = BXH_Int("ch_crosshair45");
	/* as cgame: the gap in percent of the size, the lines run from it out to the size */
	BE_XhairGapShare(&style, base, BXH_Value("ch_customCrosshairGap"));
	style.outline = BXH_Int("ch_customCrosshairOutline") ? BXH_Value("ch_customCrosshairOutlineThickness") : 0.0f;
	style.dotOutline = BXH_Int("ch_customCrosshairDotOutline") ? BXH_Value("ch_customCrosshairDotOutlineThickness") : 0.0f;

	/* as cgame: the lines have the color and the transparency of the crosshair; the
	   dot has the same, or a color of its own when ch_customCrosshairDotColor is
	   set; the color of a hit stays */
	lineColor = color;
	dotColor = color;
	{
		int time = uis.realtime - bxh_hitTime;
		int action = BXH_Int("ch_crosshairAction");

		if (!(action & (BXH_DECOR_COLOR | BXH_DECOR_DAMAGE)) || time <= 0 || time >= (int)BXH_Value("ch_crosshairActionTime"))
		{
			if (BEUI_PreviewColorCvar("ch_customCrosshairDotColor", ownDotColor))
			{
				dotColor = ownDotColor;
			}
		}
	}
	if (!BEUI_PreviewColorCvar("ch_customCrosshairOutlineRGB", outlineColor))
	{
		Vector4Set(outlineColor, 0.0f, 0.0f, 0.0f, 1.0f);
	}
	if (!BEUI_PreviewColorCvar("ch_customCrosshairDotOutlineRGB", dotOutlineColor))
	{
		Vector4Set(dotOutlineColor, 0.0f, 0.0f, 0.0f, 1.0f);
	}

	/* cx, cy are menu units; the crosshair is built and drawn in pixels, clipped like every menu quad */
	px = cx * uis.scale + uis.biasX;
	py = cy * uis.scale + uis.biasY;
	BE_XhairBuild(&style, 1.0f, 0, 0, &bxGeom);
	pulse *= uis.glconfig.vidWidth / BE_XHAIR_REFERENCE;

	for (pass = 0; pass < BE_XHAIR_PASSES; pass++)
	{
		if (!bxGeom.count[pass])
		{
			continue;
		}
		switch (pass)
		{
			case BE_XHAIR_OUTLINE:
				Vector4Copy(outlineColor, c);
				passAlpha = fade * BXH_Value("ch_customCrosshairOutlineAlpha");
				break;
			case BE_XHAIR_DOT_OUTLINE:
				Vector4Copy(dotOutlineColor, c);
				passAlpha = fade * BXH_Value("ch_customCrosshairDotOutlineAlpha");
				break;
			case BE_XHAIR_DOT:
				Vector4Copy(dotColor, c);
				passAlpha = fade * BXH_Value("ch_customCrosshairDotAlpha");
				break;
			default:
				Vector4Copy(lineColor, c);
				passAlpha = lineColor[3];
				break;
		}
		if (passAlpha <= 0.0f)
		{
			continue;
		}
		if (passAlpha > 1.0f)
		{
			passAlpha = 1.0f;
		}
		c[3] = passAlpha;
		trap_R_SetColor(c);
		for (i = 0; i < bxGeom.count[pass]; i++)
		{
			const float* r = bxGeom.rect[pass][i];
			UI_OSPDrawPic(px + r[0] * pulse, py + r[1] * pulse, r[2] * pulse, r[3] * pulse,
			     0, 0, 0, 0, uis.whiteShader);
		}
	}
	trap_R_SetColor(NULL);
}

static void BXH_DrawScene(const uikRect_t* box)
{
	static vec4_t bg1 = { 0.22f, 0.22f, 0.24f, 1.0f };
	static vec4_t bg2 = { 0.30f, 0.30f, 0.32f, 1.0f };
	vec4_t color;
	float  cx;
	float  cy;
	float  size;
	int    action;
	int    i;

	i = BXH_BgIndex();
	if (i > 0)
	{
		/* picture cropped to the box aspect (pictures are square or wider) */
		float t = (box->h / box->w) * 0.5f;

		if (t > 0.5f)
		{
			t = 0.5f;
		}
		UIK_ImageST(bxh_bg[i - 1], box->x, box->y, box->w, box->h, 0.0f, 0.5f - t, 1.0f, 0.5f + t);
	}
	else
	{
		/* plain: two tones, so light and dark crosshairs both read */
		UIK_FillRect(box->x, box->y, box->w, box->h, bg1);
		for (i = 0; i < 4; i++)
		{
			UIK_FillRect(box->x + box->w * i / 4.0f, box->y + box->h * 0.5f, box->w / 8.0f, box->h * 0.5f, bg2);
		}
	}
	UIK_DrawFrame(box->x, box->y, box->w, box->h, 1.0f, uik_theme.panelBorder);

	BXH_UpdateScale(box);
	cx = box->x + box->w * 0.5f + BXH_Value("cg_crosshairX") * bxh_scaleX;
	cy = box->y + box->h * 0.5f + BXH_Value("cg_crosshairY") * bxh_scaleY;

	UIK_PushClip(box->x + 1.0f, box->y + 1.0f, box->w - 2.0f, box->h - 2.0f);

	/* decoration first, like cgame */
	action = BXH_Int("ch_crosshairDecorAction");
	BXH_Color("ch_crosshairDecor", action, BXH_Value("ch_crosshairDecorActionTime"), color);
	color[3] = 1.0f - BXH_Value("ch_crosshairDecorOpaque");
	if (action & BXH_DECOR_SHOW)
	{
		color[3] = BXH_HitVisibility(color[3], BXH_Value("ch_crosshairDecorActionTime"));
	}
	size = BXH_Value("ch_crosshairDecorSize");
	if (action & BXH_DECOR_PULSE)
	{
		size *= BXH_Pulse(BXH_Value("ch_crosshairDecorActionTime"), BXH_Value("ch_crosshairDecorActionScale"), bxh_hitTime);
	}
	BXH_DrawPart(BXH_DecorShader(), cx, cy, size, color);

	/* crosshair */
	action = BXH_Int("ch_crosshairAction");
	if (BXH_Int("cg_crosshairHealth"))
	{
		BXH_HealthColor(bxh_healthSteps[bxh_healthStep], color);
	}
	else
	{
		BXH_Color("ch_crosshair", action, BXH_Value("ch_crosshairActionTime"), color);
	}
	color[3] = 1.0f - BXH_Value("ch_crosshairOpaque");
	if (action & BXH_DECOR_SHOW)
	{
		color[3] = BXH_HitVisibility(color[3], BXH_Value("ch_crosshairActionTime"));
	}
	size = BXH_Value("cg_crosshairSize");
	if (BXH_Int("cg_crosshairPulse"))
	{
		size *= BXH_Pulse(200.0f, 2.0f, bxh_pickupTime);
	}
	else if (action & BXH_DECOR_PULSE)
	{
		size *= BXH_Pulse(BXH_Value("ch_crosshairActionTime"), BXH_Value("ch_crosshairActionScale"), bxh_hitTime);
	}
	if (BXH_IsPixel())
	{
		BXH_DrawPixel(cx, cy, size, color);
		UIK_PopClip();
		return;
	}
	BXH_DrawPart(BXH_CrosshairShader(), cx, cy, size, color);

	UIK_PopClip();
}

static void BXH_Hit(int damage)
{
	bxh_hitTime = uis.realtime;
	bxh_hitDamage = damage;
}

void BEUI_CrosshairSliderChanged(const char* cvar)
{
	int i;

	for (i = 0; i < (int)ARRAY_LEN(bxh_weapons); i++)
	{
		if (!Q_stricmp(cvar, bxh_weapons[i].cvar))
		{
			bxh_weapon = i;
			return;
		}
	}
}

/* bxh_weapons follows weapon_t from WP_NONE through WP_BFG. */
static void BXH_WeaponButton(int index, const uikRect_t* r)
{
	qhandle_t icon = index ? trap_R_RegisterShaderNoMip(BG_FindItemForWeapon((weapon_t)index)->icon) : 0;

	if (UIK_ChipRect(bxh_weapons[index].label, icon, index == bxh_weapon, r))
		bxh_weapon = index;
}

#define BXH_SELECTION "ui_crosshairPreset"
static char bxhFiles[16384];
static const char* bxhNames[256];
static int bxhCount;

static void BXH_ListPresets(void)
{
	char* file = bxhFiles;
	int i, j, len;
	int n = trap_FS_GetFileList(BXH_DIR, ".cfg", bxhFiles, sizeof(bxhFiles));
	bxhCount = 0;
	for (i = 0; i < n && bxhCount < ARRAY_LEN(bxhNames); i++, file += len + 1)
	{
		len = strlen(file);
		if (len < 5 || Q_stricmp(file + len - 4, ".cfg")) continue;
		file[len - 4] = 0;
		if (!BXH_ValidName(file)) continue;
		for (j = bxhCount; j > 0 && Q_stricmp(bxhNames[j-1], file) > 0; j--)
			bxhNames[j] = bxhNames[j-1];
		bxhNames[j] = file;
		bxhCount++;
	}
}

static int BXH_ReadPreset(const char* name, char* data)
{
	fileHandle_t f;
	int len;
	if (!BXH_ValidName(name)) return 0;
	len = trap_FS_FOpenFile(va(BXH_DIR "/%s.cfg", name), &f, FS_READ);
	if (!f) return 0;
	if (data && len > 0 && len < BXH_BYTES)
	{
		trap_FS_Read(data, len, f);
		data[len] = 0;
	}
	trap_FS_FCloseFile(f);
	return !data || (len > 0 && len < BXH_BYTES && strlen(data) == len);
}

static const char* BXH_SavePreset(char* name, int overwrite)
{
	static char data[BXH_BYTES], check[BXH_BYTES], copy[BXH_BYTES];
	char* current[ARRAY_LEN(bxhFields)];
	fileHandle_t f;
	int i;
	if (!BXH_EncodePreset(data)) return "Invalid settings";
	Q_strncpyz(copy, data, sizeof(copy));
	if (!BXH_ParsePreset(copy, current)) return "Invalid settings";
	BXH_ListPresets();
	for (i = 0; i < bxhCount; i++)
	{
		if (BXH_ReadPreset(bxhNames[i], check) && BXH_SamePreset(current, check))
		{
			trap_Cvar_Set(BXH_SELECTION, bxhNames[i]);
			return "Already saved";
		}
	}
	if (!name[0])
	{
		for (i = 1; i <= ARRAY_LEN(bxhNames); i++)
		{
			Com_sprintf(name, BXH_NAME, "crosshair%d", i);
			if (!BXH_ReadPreset(name, NULL)) break;
		}
		if (i > ARRAY_LEN(bxhNames)) return "List full";
	}
	if (!BXH_ValidName(name)) return "Use A-Z 0-9 _ -";
	if (!overwrite && BXH_ReadPreset(name, NULL)) return NULL;
	trap_FS_FOpenFile(va(BXH_DIR "/%s.cfg", name), &f, FS_WRITE);
	if (!f) return "Save failed";
	trap_FS_Write(data, strlen(data), f);
	trap_FS_FCloseFile(f);
	if (!BXH_ReadPreset(name, check) || strcmp(data, check)) return "Save failed";
	BXH_ListPresets();
	trap_Cvar_Set(BXH_SELECTION, name);
	name[0] = 0;
	return "Saved";
}

static void BXH_Presets(uikRect_t r)
{
	static char name[BXH_NAME], data[BXH_BYTES];
	static const char* status = "";
	static int confirm;
	char selected[MAX_CVAR_VALUE_STRING];
	float width = r.w;

	r.w = width - 49;
	if (bxhCount && UIK_CvarDropdown(BXH_SELECTION, bxhNames, bxhNames, bxhCount, &r))
	{
		trap_Cvar_VariableStringBuffer(BXH_SELECTION, selected, sizeof(selected));
		confirm = 0;
		if (BXH_ReadPreset(selected, data) && BXH_DecodePreset(data))
		{
			status = "Loaded";
			name[0] = 0;
		}
		else status = "Invalid preset";
	}
	if (!bxhCount)
		UIK_Text(r.x, r.y + r.h * 0.5f, "No presets", UIK_TEXT_SMALL, uik_theme.textDim, UIK_VCENTER);
	r.x += width - 47;
	r.w = 47;
	if (UIK_ChipRect("RESCAN", 0, qfalse, &r))
	{
		confirm = 0;
		BXH_ListPresets();
		status = "";
	}
	r.x -= width - 47;
	r.w = width;
	r.y += r.h + 2;
	if (UIK_TextField("presetName", name, sizeof(name), &r, "Preset name"))
	{
		confirm = 0;
		status = "";
	}
	r.y += r.h + 2;
	r.w = (width - 2) * 0.5f;
	if (UIK_ChipRect(confirm ? "YES" : "SAVE", 0, qfalse, &r))
	{
		status = BXH_SavePreset(name, confirm);
		confirm = status == NULL;
		if (confirm) status = "Overwrite?";
	}
	r.x += r.w + 2;
	if (UIK_ChipRect(confirm ? "NO" : "PASTE", 0, qfalse, &r))
	{
		if (confirm)
		{
			confirm = 0;
			status = "Cancelled";
		}
		else
		{
			data[0] = 0;
			trap_GetClipboardData(data, sizeof(data));
			if (!data[0]) status = "Clipboard empty";
			else if (strlen(data) >= sizeof(data) - 1 || !BXH_DecodePreset(data))
				status = "Invalid preset";
			else
			{
				trap_Cvar_Set(BXH_SELECTION, "");
				status = "Pasted";
			}
		}
	}
	UIK_Text(r.x - r.w - 2, r.y + r.h * 1.5f + 2, status, UIK_TEXT_SMALL, uik_theme.textDim, UIK_VCENTER);
}

qboolean BEUI_DrawCrosshairPreview(const uikRect_t* r, qboolean pinned)
{
	static const char* const hits[] = { "H", "M", "L" };
	static const int damage[] = { 65, 40, 15 };
	uikRect_t box;
	uikRect_t b;
	qboolean pinClicked;
	static qboolean presets;
	float left = r->x + 6.0f;
	float width = r->w - 12.0f;
	float panel = Com_Clamp(108.0f, 160.0f, width * 0.26f);
	float cell = (panel - 4.0f) / 3.0f;
	float right = left + width - panel;
	int i;

	box.x = left + panel + 5.0f;
	box.y = r->y + 4.0f;
	box.w = width - 2.0f * (panel + 5.0f);
	box.h = r->h - 8.0f;

	UIK_PushId("xhair");
	b.x = left;
	b.y = box.y;
	b.w = panel;
	b.h = (box.h - 6.0f) / 4.0f;
	if (presets)
		BXH_Presets(b);
	else
	{
		BXH_WeaponButton(0, &b);
		b.w = cell;
		for (i = 1; i < (int)ARRAY_LEN(bxh_weapons); i++)
		{
			b.x = left + ((i - 1) % 3) * (cell + 2.0f);
			b.y = box.y + (1 + (i - 1) / 3) * (b.h + 2.0f);
			BXH_WeaponButton(i, &b);
		}
	}

	b.x = right;
	b.w = panel - 43.0f;
	b.y = box.y;
	b.h = 15.0f;
	if (UIK_ChipRect("PRESETS", 0, presets, &b))
	{
		presets = !presets;
		if (presets) BXH_ListPresets();
	}

	b.w = 40.0f;
	b.h = 15.0f;
	b.x = right + panel - b.w;
	b.y = box.y;
	pinClicked = UIK_ChipRect(pinned ? "UNPIN" : "PIN", 0, pinned, &b);
	UIK_FillRect(right, box.y + 19.0f, panel, 1.0f, uik_theme.panelBorder);

	b.x = right;
	b.y = box.y + 24.0f;
	b.h = (box.h - 28.0f) / 3.0f;
	b.w = panel;
	if (UIK_ChipRect("HIT", 0, qfalse, &b))
		BXH_Hit(100);
	b.y += b.h + 2.0f;
	b.w = cell;
	for (i = 0; i < 3; i++)
	{
		b.x = right + i * (cell + 2.0f);
		if (UIK_ChipRect(hits[i], 0, qfalse, &b))
			BXH_Hit(damage[i]);
	}
	b.x = right;
	b.y += b.h + 2.0f;
	b.w = panel;
	if (UIK_ChipRect("PICKUP", 0, qfalse, &b))
		bxh_pickupTime = uis.realtime;

	BXH_DrawScene(&box);

	/* background switch: arrows over the left / right edge of the box, number at the bottom */
	if (bxh_numBg > 0)
	{
		static vec4_t shade = { 0.0f, 0.0f, 0.0f, 0.5f };
		static vec4_t shadeHot = { 0.0f, 0.0f, 0.0f, 0.75f };
		int   bg = BXH_BgIndex();
		int   count = bxh_numBg + 1;     /* plain + pictures */
		int   delta = 0;
		int   side;
		char  num[8];
		float tw;

		for (side = 0; side < 2; side++)
		{
			uikId_t id = UIK_Id(side ? "bgNext" : "bgPrev");
			qboolean hot;

			b.w = 14.0f;
			b.h = box.h - 2.0f;
			b.y = box.y + 1.0f;
			b.x = side ? box.x + box.w - 1.0f - b.w : box.x + 1.0f;
			if (UIK_ClickNav(id, &b))
			{
				delta = side ? 1 : -1;
				trap_S_StartLocalSound(menu_move_sound, CHAN_LOCAL_SOUND);
			}
			hot = UIK_IsHotNav(id);
			UIK_FillRect(b.x, b.y, b.w, b.h, hot ? shadeHot : shade);
			UIK_Text(b.x + b.w * 0.5f, b.y + b.h * 0.5f, side ? ">" : "<", UIK_TEXT_NORMAL,
			         UIK_HOT(hot, colorWhite), UIK_ALIGN_CENTER | UIK_VCENTER);
		}
		if (delta)
		{
			bg = (bg + delta + count) % count;
			trap_Cvar_Set("ui_xhairPreviewBg", va("%d", bg));
		}

		Com_sprintf(num, sizeof(num), "%d", bg + 1);
		tw = UIK_TextWidth(num, UIK_TEXT_SMALL) + 10.0f;
		UIK_FillRect(box.x + (box.w - tw) * 0.5f, box.y + box.h - 14.0f, tw, 13.0f, shade);
		UIK_Text(box.x + box.w * 0.5f, box.y + box.h - 7.5f, num, UIK_TEXT_SMALL, colorWhite,
		         UIK_ALIGN_CENTER | UIK_VCENTER);
	}

	/* simulated health while the crosshair is colored by it */
	if (BXH_Int("cg_crosshairHealth"))
	{
		int n = (int)ARRAY_LEN(bxh_healthSteps);

		b.x = box.x + 18.0f;
		b.y = box.y + box.h - 16.0f;
		b.w = 66.0f;
		b.h = 13.0f;
		bxh_healthStep = (bxh_healthStep + UIK_Stepper("xhp", va("HP %d", bxh_healthSteps[bxh_healthStep]), &b) + n) % n;
	}

	UIK_PopId();
	return pinClicked;
}
