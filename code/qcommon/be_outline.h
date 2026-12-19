// Shared by the game and the model preview. Each VM owns its shader handles.
static qhandle_t beOutlineSmooth[32], beOutlineFallback[8], beOutlineLegacy[2];
static int beOutlineCount;

static void BE_RegisterOutlines(void)
{
	int i;

	beOutlineCount = 32;
	for (i = 0; i < 32; i++)
	{
		beOutlineSmooth[i] = trap_R_RegisterShaderNoMip(va("beOutlineS%d", i));
		if (!beOutlineSmooth[i])
			break;
	}
	if (i == 32)
		return;

	beOutlineCount = 8;
	for (i = 0; i < 8; i++)
	{
		beOutlineFallback[i] = trap_R_RegisterShaderNoMip(va("beOutline%d", i));
		if (!beOutlineFallback[i])
		{
			beOutlineCount = -1;
			beOutlineLegacy[0] = trap_R_RegisterShaderNoMip("outlineThin");
			beOutlineLegacy[1] = trap_R_RegisterShaderNoMip("outlineMedium");
			return;
		}
	}
}

static qhandle_t BE_OutlineShader(float width, int size)
{
	static const float widths[] = {0.4f, 0.6f, 0.9f, 1.3f, 1.8f, 2.5f, 3.5f, 5.0f};
	int i = 0;
	float step = 0.25f;

	if (beOutlineCount == 32)
	{
		// Geometric midpoint between adjacent deformation widths.
		while (i < 31 && width > step * 1.0724f)
		{
			step *= 1.15f;
			i++;
		}
		return beOutlineSmooth[i];
	}
	if (beOutlineCount == 8)
	{
		while (i < 7 && widths[i] < width)
			i++;
		return beOutlineFallback[i];
	}
	return beOutlineLegacy[size == 1 ? 0 : 1];
}

static void BE_AddOutline(const refEntity_t* part, const refdef_t* view, float tanHalfFov,
                          int size, qboolean edge, const byte* rgba)
{
	refEntity_t shell;
	float scale, pixels;
	qhandle_t colorShader;

	if (!part->hModel || view->height <= 0)
		return;
	if (!beOutlineCount)
		BE_RegisterOutlines();

	scale = Distance(view->vieworg, part->origin) * 2.0f * tanHalfFov / view->height;
	pixels = size == 1 ? 1.4f : 2.2f;
	colorShader = BE_OutlineShader(pixels * scale, size);
	if (!colorShader)
		return;

	shell = *part;
	shell.customSkin = 0;
	shell.renderfx = (shell.renderfx & ~RF_SHADOW_PLANE) | RF_NOSHADOW;
	if (edge)
	{
		shell.customShader = BE_OutlineShader((pixels + 1.0f) * scale, size);
		if (shell.customShader != colorShader)
		{
			shell.shaderRGBA[0] = shell.shaderRGBA[1] = shell.shaderRGBA[2] = 0;
			shell.shaderRGBA[3] = rgba[3];
			trap_R_AddRefEntityToScene(&shell);
		}
	}
	shell.customShader = colorShader;
	memcpy(shell.shaderRGBA, rgba, 4);
	trap_R_AddRefEntityToScene(&shell);
}
