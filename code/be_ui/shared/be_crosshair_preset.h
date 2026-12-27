/* Presets are data. Validate the entire file before changing any cvar. */
#define BXH_DIR "customCrosshairs"
#define BXH_NAME 32
#define BXH_BYTES 4096
static const struct
{
	const char* name;
	const char* initial;
	int low, high; /* hundredths, or -1 for colour strings */
} bxhFields[] = {
	{"ch_customCrosshair", "1", 100, 100},
	{"ch_customCrosshairShape", "0", 0, 200},
	{"ch_crosshair45", "0", 0, 100},
	{"cg_crosshairSize", "24", 100, 12800},
	{"ch_customCrosshairThickness", "2", 100, 3200},
	{"ch_customCrosshairGap", "0.1", 0, 100},
	{"ch_crosshairColor", "White", -1, 0},
	{"ch_crosshairOpaque", "0", 0, 100},
	{"ch_customCrosshairOutline", "1", 0, 100},
	{"ch_customCrosshairOutlineThickness", "1", 100, 500},
	{"ch_customCrosshairOutlineAlpha", "1", 0, 100},
	{"ch_customCrosshairOutlineRGB", "000000", -1, 0},
	{"ch_customCrosshairDot", "0", 0, 100},
	{"ch_customCrosshairDotSize", "0", 0, 6400},
	{"ch_customCrosshairDotAlpha", "1", 0, 100},
	{"ch_customCrosshairDotColor", "", -1, 0},
	{"ch_customCrosshairDotOutline", "1", 0, 100},
	{"ch_customCrosshairDotOutlineThickness", "1", 100, 500},
	{"ch_customCrosshairDotOutlineAlpha", "1", 0, 100},
	{"ch_customCrosshairDotOutlineRGB", "000000", -1, 0},
	{"cg_crosshairHealth", "0", 0, 100},
	{"cg_crosshairPulse", "0", 0, 100},
	{"ch_crosshairAction", "0", 0, 1500},
	{"ch_crosshairActionTime", "400", 5000, 100000},
	{"ch_crosshairActionScale", "2", 10, 400},
	{"ch_crosshairActionColor", "red", -1, 0},
	{"ch_crosshairActionColorLow", "white", -1, 0},
	{"ch_crosshairActionColorMid", "yellow", -1, 0},
	{"ch_crosshairActionColorHigh", "orange", -1, 0}
};

static int BXH_Alnum(char c)
{
	return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static int BXH_ValidName(const char* name)
{
	int i;
	if (!name[0] || strlen(name) >= BXH_NAME) return 0;
	for (i = 0; name[i]; i++)
		if (!BXH_Alnum(name[i]) && name[i] != '_' && name[i] != '-') return 0;
	return 1;
}

static int BXH_ValidValue(int field, const char* text)
{
	int i, dots = 0, digits = 0;
	float value;
	if (bxhFields[field].low < 0)
	{
		if (strlen(text) > 8) return 0;
		for (i = 0; text[i]; i++)
			if (!BXH_Alnum(text[i]) && text[i] != '#') return 0;
		return 1;
	}
	for (i = 0; text[i]; i++)
	{
		if (text[i] == '.') dots++;
		else if (text[i] >= '0' && text[i] <= '9') digits++;
		else return 0;
	}
	if (!digits || dots > 1 || digits > 12) return 0;
	value = atof(text);
	return value >= bxhFields[field].low / 100.0f && value <= bxhFields[field].high / 100.0f;
}

static int BXH_EncodePreset(char* data)
{
	char value[64], line[128];
	int i;
	data[0] = 0;
	for (i = 0; i < ARRAY_LEN(bxhFields); i++)
	{
		trap_Cvar_VariableStringBuffer(bxhFields[i].name, value, sizeof(value));
		if (!i || (!value[0] && bxhFields[i].low >= 0))
			Q_strncpyz(value, bxhFields[i].initial, sizeof(value));
		if (!BXH_ValidValue(i, value)) return 0;
		/* Several engines expose only the first clipboard line to the UI. */
		Com_sprintf(line, sizeof(line), "%sseta %s \"%s\"", i ? "; " : "", bxhFields[i].name, value);
		if (strlen(data) + strlen(line) >= BXH_BYTES) return 0;
		Q_strcat(data, BXH_BYTES, line);
	}
	return 1;
}

static int BXH_ParsePreset(char* data, char** values)
{
	char *p = data, *key, *value;
	int i, count = 0;
	memset(values, 0, sizeof(*values) * ARRAY_LEN(bxhFields));
	while (*p)
	{
		while (*p && *p <= ' ') p++;
		if (!*p) break;
		if (Q_strncmp(p, "seta ", 5)) return 0;
		p += 5;
		key = p;
		while (*p && *p != ' ') p++;
		if (!*p) return 0;
		*p++ = 0;
		if (*p++ != '"') return 0;
		value = p;
		while (*p && *p != '"') p++;
		if (!*p) return 0;
		*p++ = 0;
		if (*p == ';') p++;
		else if (*p && *p != '\n' && *p != '\r') return 0;
		for (i = 0; i < ARRAY_LEN(bxhFields); i++)
			if (!strcmp(key, bxhFields[i].name)) break;
		if (i == ARRAY_LEN(bxhFields) || values[i] || !BXH_ValidValue(i, value)) return 0;
		values[i] = value;
		count++;
	}
	return count == ARRAY_LEN(bxhFields);
}

static int BXH_SamePreset(char* const* current, char* data)
{
	char* saved[ARRAY_LEN(bxhFields)];
	int i;
	if (!BXH_ParsePreset(data, saved)) return 0;
	for (i = 0; i < ARRAY_LEN(bxhFields); i++)
	{
		if (bxhFields[i].low >= 0)
		{
			if ((float)atof(current[i]) != (float)atof(saved[i])) return 0;
		}
		else if (strlen(current[i]) == 1 || strlen(saved[i]) == 1)
		{
			/* T/E and t/e have distinct meanings. */
			if (strcmp(current[i], saved[i])) return 0;
		}
		else if (Q_stricmp(current[i], saved[i])) return 0;
	}
	return 1;
}

static int BXH_DecodePreset(char* data)
{
	char* values[ARRAY_LEN(bxhFields)];
	int i;
	if (!BXH_ParsePreset(data, values)) return 0;
	for (i = 0; i < ARRAY_LEN(bxhFields); i++)
		UIK_CvarSet(bxhFields[i].name, values[i]);
	return 1;
}
