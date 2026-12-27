/* Custom crosshair masks share the sprite hit effects and scale. */
#include "cg_local.h"
#include "../be_ui/shared/be_crosshair_px.h"
#include "../be_ui/shared/be_crosshair_cache.h"

/* bits of ch_crosshairAction: shown by a hit and fading out, the color of a hit, a color by damage */
#define PX_ACTION_SHOW          2
#define PX_ACTION_HIT_COLOR     4
#define PX_ACTION_DAMAGE_COLOR  8

/* ch_customCrosshair is on and the crosshair of the weapon in use is not hidden */
static qboolean     pxSelected;


/* the colors of ch_customCrosshairDotColor, ch_customCrosshairOutlineRGB and
   ch_customCrosshairDotOutlineRGB, read again when the cvar changes */
static vec4_t pxDotColor = { 1.0f, 1.0f, 1.0f, 1.0f };
static vec4_t pxOutlineColor = { 0.0f, 0.0f, 0.0f, 1.0f };
static vec4_t pxDotOutlineColor = { 0.0f, 0.0f, 0.0f, 1.0f };
static int    pxDotColorModified = -1;
static qboolean pxDotColorSet;     /* ch_customCrosshairDotColor holds a color */
static int    pxOutlineColorModified = -1;
static int    pxDotOutlineColorModified = -1;

/*
================
CG_CrosshairPxSelect

Tells whether the crosshair of the weapon in use may be drawn: CG_DrawCrosshair
calls it with qfalse, CG_CrosshairGetShader() with qtrue once it has got past
what hides the crosshair (the lightning gun firing). The custom crosshair is
the one selected only when ch_customCrosshair is on.
================
*/
void CG_CrosshairPxSelect(qboolean shown)
{
	pxSelected = (shown && ch_customCrosshair.integer) ? qtrue : qfalse;
}

qboolean CG_CrosshairPxSelected(void)
{
	return pxSelected;
}

/*
================
CG_CrosshairEnabled

The crosshair is on: the custom one, or the sprite one (cg_drawCrosshair 0
turns it off). What is drawn at the crosshair, the names of the players
under it, follows this.
================
*/
qboolean CG_CrosshairEnabled(void)
{
	return (ch_customCrosshair.integer || cg_drawCrosshair.integer) ? qtrue : qfalse;
}

/*
================
CG_CrosshairPxDraw

scale is the size the sprite crosshair would be drawn with this frame:
cg_crosshairSize by the pulse and by the distance scale. It is the size of
the custom crosshair. Returns qtrue when the custom crosshair is the
selected one.
================
*/
qboolean CG_CrosshairPxDraw(const vec4_t color, float scale)
{
	beXhairStyle_t style;
	const float* lineColor;
	const float* dotColor;
	vec4_t c;
	float hitTime, period, fade, pulse, passAlpha;
	int pass, i, ready;
	float px, py;

	if (!pxSelected)
	{
		return qfalse;
	}

	/* ch_crosshairAction 2: invisible, shown by a hit, fading out over the
	   action time; the lines, the dot and the outlines fade together */
	fade = 1.0f;
	period = ch_crosshairActionTime.value;
	hitTime = (float)(cg.time - cgs.osp.lastHitTime);
	if (ch_crosshairAction.integer & PX_ACTION_SHOW)
	{
		fade = (period > 0.0f && hitTime > 0.0f && hitTime < period) ? 1.0f - hitTime / period : 0.0f;
	}
	if (fade <= 0.0f)
	{
		return qtrue;
	}

	/* Pulse and distance affect only the final quad size. */
	if (cg_crosshairSize.value > 0.0f)
	{
		pulse = scale / cg_crosshairSize.value;
	}
	else
	{
		pulse = 1.0f;
	}

	style.thickness = ch_customCrosshairThickness.value;
	style.dot = ch_customCrosshairDot.integer;
	style.dotSize = ch_customCrosshairDotSize.value;
	style.shape = BE_XhairShape(ch_customCrosshairShape.integer, ch_crosshair45.integer);
	style.turn = ch_crosshair45.integer;
	/* the gap in percent of the size: the lines run from it out to the size */
	BE_XhairGapShare(&style, cg_crosshairSize.value, ch_customCrosshairGap.value);
	style.outline = ch_customCrosshairOutline.integer ? ch_customCrosshairOutlineThickness.value : 0.0f;
	style.dotOutline = ch_customCrosshairDotOutline.integer ? ch_customCrosshairDotOutlineThickness.value : 0.0f;

	/* the lines have the color and the opacity of the sprite crosshair: crosshair
	   color, health color, hit colors. The dot has the same, or a color of its
	   own when ch_customCrosshairDotColor is set; the color of a hit stays then too */
	lineColor = color;
	dotColor = color;
	if (!(ch_crosshairAction.integer & (PX_ACTION_HIT_COLOR | PX_ACTION_DAMAGE_COLOR)) ||
	        !(hitTime > 0.0f && hitTime < period))
	{
		if (pxDotColorModified != ch_customCrosshairDotColor.modificationCount)
		{
			pxDotColorModified = ch_customCrosshairDotColor.modificationCount;
			Vector4Set(pxDotColor, 1.0f, 1.0f, 1.0f, 1.0f);
			pxDotColorSet = CG_ParseColorStr(ch_customCrosshairDotColor.string, pxDotColor);
		}
		if (pxDotColorSet)
		{
			dotColor = pxDotColor;
		}
	}

	if (pxOutlineColorModified != ch_customCrosshairOutlineRGB.modificationCount)
	{
		pxOutlineColorModified = ch_customCrosshairOutlineRGB.modificationCount;
		Vector4Set(pxOutlineColor, 0.0f, 0.0f, 0.0f, 1.0f);
		CG_ParseColorStr(ch_customCrosshairOutlineRGB.string, pxOutlineColor);
	}

	if (pxDotOutlineColorModified != ch_customCrosshairDotOutlineRGB.modificationCount)
	{
		pxDotOutlineColorModified = ch_customCrosshairDotOutlineRGB.modificationCount;
		Vector4Set(pxDotOutlineColor, 0.0f, 0.0f, 0.0f, 1.0f);
		CG_ParseColorStr(ch_customCrosshairDotOutlineRGB.string, pxDotOutlineColor);
	}

	px = (float)cg_crosshairX.integer * cgs.screenXScale_Old + cg.refdef.x + cg.refdef.width * 0.5f;
	py = (float)cg_crosshairY.integer * cgs.screenYScale_Old + cg.refdef.y + cg.refdef.height * 0.5f;
	ready = BX_Prepare(&style);
	pulse *= cgs.glconfig.vidWidth / BE_XHAIR_REFERENCE;

	for (pass = 0; pass < BE_XHAIR_PASSES; pass++)
	{
		if (!(ready && bxLayers[pass].shader ? bxMask.count[pass] : bxGeom.count[pass]))
		{
			continue;
		}
		switch (pass)
		{
			case BE_XHAIR_OUTLINE:
				/* the frame around the lines: no pixel of it is drawn twice and
				   none lies under the lines, so a transparent one is even, and
				   lines made transparent leave it alone */
				Vector4Copy(pxOutlineColor, c);
				passAlpha = fade * ch_customCrosshairOutlineAlpha.value;
				break;
			case BE_XHAIR_DOT_OUTLINE:
				Vector4Copy(pxDotOutlineColor, c);
				passAlpha = fade * ch_customCrosshairDotOutlineAlpha.value;
				break;
			case BE_XHAIR_DOT:
				Vector4Copy(dotColor, c);
				passAlpha = fade * ch_customCrosshairDotAlpha.value;
				break;
			default:
				/* the lines: the opacity of the sprite crosshair, what the hit reaction left of it included */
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
		if (ready && bxLayers[pass].shader)
		{
			float side = bxLayers[pass].side * pulse / BX_TEXTURE_SCALE;
			trap_R_DrawStretchPic(px - side * 0.5f, py - side * 0.5f, side, side, 0, 0, 1, 1, bxLayers[pass].shader);
		}
		else
		{
			for (i = 0; i < bxGeom.count[pass]; i++)
			{
				const float* r = bxGeom.rect[pass][i];
				trap_R_DrawStretchPic(px + r[0] * pulse, py + r[1] * pulse, r[2] * pulse, r[3] * pulse,
				     0, 0, 0, 0, cgs.media.whiteShader);
			}
		}
	}

	return qtrue;
}
