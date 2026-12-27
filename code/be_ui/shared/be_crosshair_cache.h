/* One white alpha mask per pass. Positions are relative to the centre at
   reference resolution. Only the final quads follow pulse and distance. */
#define BX_MAX_SIDE 1024
#define BX_TEXTURE_SCALE 2
#define BX_GRID 8
/* Half-grid units preserve the exact centre of odd-width raster rows. */
#define BX_SAMPLES (2 * BX_GRID / BX_TEXTURE_SCALE)
typedef struct
{
	qhandle_t shader;
	int side;
	char path[MAX_QPATH];
} bxLayer_t;

static beXhairGeom_t bxGeom, bxMask;
static bxLayer_t bxLayers[BE_XHAIR_PASSES];

/* Keep the reference grid for axis-aligned edges. Curves and diagonals
   use a finer grid, centred on the same pixel as the preview and dot. */
static void BX_BuildMask(const beXhairStyle_t* s)
{
	int pass, i, j;
	int curved = s->shape == BE_XHAIR_CIRCLE || s->shape == BE_XHAIR_X ||
	             (s->shape == BE_XHAIR_SQUARE && s->turn);
	if (curved)
		BE_XhairBuild(s, BX_GRID, BX_GRID / 2, BX_GRID / 2, &bxMask);
	for (pass = 0; pass < BE_XHAIR_PASSES; pass++)
	{
		int smooth = curved && (pass == BE_XHAIR_LINES || pass == BE_XHAIR_OUTLINE);
		if (!smooth) bxMask.count[pass] = bxGeom.count[pass];
		for (i = 0; i < bxMask.count[pass]; i++)
		{
			float* r = bxMask.rect[pass][i];
			for (j = 0; j < 4; j++)
				r[j] = smooth ? 2 * r[j] - (j < 2 ? 1 : 0) : bxGeom.rect[pass][i][j] * (2 * BX_GRID);
		}
	}
}

/* TGA type 10. All pixels have white RGB, so only alpha varies.
   Limit packets to 128 pixels and never cross a scanline. */
static int BX_WriteRows(const byte* alpha, int side, int rows, fileHandle_t file)
{
	static byte packets[8192];
	int used = 0, total = 0, x, y, n;
	for (y = 0; y < rows; y++, alpha += side)
	{
		for (x = 0; x < side; x += n)
		{
			for (n = 1; n < 128 && x + n < side && alpha[x+n] == alpha[x]; n++) {}
			if (used + 5 > sizeof(packets))
			{
				trap_FS_Write(packets, used, file);
				total += used;
				used = 0;
			}
			packets[used++] = 128 + n - 1;
			packets[used++] = 255;
			packets[used++] = 255;
			packets[used++] = 255;
			packets[used++] = alpha[x];
		}
	}
	trap_FS_Write(packets, used, file);
	return total + used;
}

static int BX_WriteMask(int pass, int side, fileHandle_t file)
{
	/* Only the coverage channel needs a scratch buffer. */
	static byte image[16 * BX_MAX_SIDE];
	int written = 18;
	byte header[18];
	int i, x, y, start, end, top, bottom, row, rows, bytes;

	memset(header, 0, sizeof(header));
	header[2] = 10;  /* RLE true colour, BGRA, bottom left */
	header[12] = header[14] = side & 255;
	header[13] = header[15] = side >> 8;
	header[16] = 32;
	header[17] = 8;
	trap_FS_Write(header, sizeof(header), file);
	rows = side < 16 ? side : 16;
	bytes = rows * side;
	for (row = 0; row < side; row += rows)
	{
		memset(image, 0, bytes);
		/* Accumulate the area of each rectangle inside each texel.
		   The builder partitions a layer into non-overlapping rectangles. */
		for (i = 0; i < bxMask.count[pass]; i++)
		{
			const float* r = bxMask.rect[pass][i];
			start = side / 2 * BX_SAMPLES + (int)r[0];
			end = start + (int)r[2];
			bottom = (side / 2 - row) * BX_SAMPLES - (int)r[1];
			top = bottom - (int)r[3];
			if (top < 0) top = 0;
			if (bottom > rows * BX_SAMPLES) bottom = rows * BX_SAMPLES;
			for (y = top; y < bottom; )
			{
				int h = BX_SAMPLES - y % BX_SAMPLES;
				if (h > bottom - y) h = bottom - y;
				for (x = start; x < end; )
				{
					int w = BX_SAMPLES - x % BX_SAMPLES;
					if (w > end - x) w = end - x;
					image[y / BX_SAMPLES * side + x / BX_SAMPLES] += w * h;
					x += w;
				}
				y += h;
			}
		}
		for (i = 0; i < bytes; i++)
		{
			int area = BX_SAMPLES * BX_SAMPLES;
			image[i] = image[i] >= area ? 255 : (image[i] * 255 + area / 2) / area;
		}
		written += BX_WriteRows(image, side, rows, file);
	}
	return written;
}

static void BX_LoadLayer(int pass)
{
	static const char* const names[] = { "outline", "dotoutline", "lines", "dot" };
	bxLayer_t* layer = &bxLayers[pass];
	unsigned int hash = (2166136261u ^ BX_GRID) * 16777619u;
	char path[MAX_QPATH], hex[9];
	fileHandle_t file;
	int i, j, side = 8, extent = 0, len, written = 0;

	if (!bxMask.count[pass])
		return;
	for (i = 0; i < bxMask.count[pass]; i++)
	{
		const float* r = bxMask.rect[pass][i];
		for (j = 0; j < 4; j++)
			hash = (hash ^ (unsigned int)(int)r[j]) * 16777619u;
		for (j = 0; j < 2; j++)
		{
			if (-r[j] > extent)
				extent = (int)-r[j];
			if (r[j] + r[j+2] > extent)
				extent = (int)(r[j] + r[j+2]);
		}
	}
	while (side <= BX_MAX_SIDE && side / 2 * BX_SAMPLES <= extent)
		side *= 2;
	/* QVM printf has no hexadecimal conversion. */
	for (i = 0; i < 8; i++)
		hex[i] = "0123456789abcdef"[(hash >> (28 - i * 4)) & 15];
	hex[8] = 0;
	Com_sprintf(path, sizeof(path), "customCrosshairs/textures/%s_%s.tga", names[pass], hex);
	if (!strcmp(layer->path, path))
		return;
	Q_strncpyz(layer->path, path, sizeof(layer->path));
	layer->shader = 0;
	layer->side = side;
	if (side > BX_MAX_SIDE)
		return;

	len = trap_FS_FOpenFile(path, &file, FS_READ);
	if (file)
		trap_FS_FCloseFile(file);
	if (len < 0)
	{
		trap_FS_FOpenFile(path, &file, FS_WRITE);
		if (!file)
			return;
		written = BX_WriteMask(pass, side, file);
		trap_FS_FCloseFile(file);
		len = trap_FS_FOpenFile(path, &file, FS_READ);
		if (file)
			trap_FS_FCloseFile(file);
	}
	/* Existing uncompressed masks remain usable under the same name. */
	if (len > 18 && (!written || len == written))
		layer->shader = trap_R_RegisterShaderNoMip(path);
}

/* Only cgame creates textures, on the first visible frame outside the menu.
   Check the key catcher only while geometry changes are pending. */
static int BX_Prepare(const beXhairStyle_t* s)
{
	static beXhairStyle_t old;
	static int initialized, pending;
	int pass;
	if (!initialized || s->shape != old.shape || s->turn != old.turn ||
	    s->thickness != old.thickness || s->length != old.length || s->gap != old.gap ||
	    s->outline != old.outline || s->dot != old.dot || s->dotSize != old.dotSize ||
	    s->dotOutline != old.dotOutline)
	{
		old = *s;
		BE_XhairBuild(s, 1.0f, 0, 0, &bxGeom);
		initialized = pending = 1;
	}
	if (pending)
	{
		if (trap_Key_GetCatcher() & KEYCATCH_UI)
			return 0;
		BX_BuildMask(s);
		for (pass = 0; pass < BE_XHAIR_PASSES; pass++)
			BX_LoadLayer(pass);
		pending = 0;
	}
	return 1;
}
