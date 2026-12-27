#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace {
using byte = unsigned char;
using fileHandle_t = int;
using qhandle_t = int;
enum { FS_READ, FS_WRITE, MAX_QPATH = 64 };
#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))
#define Com_sprintf std::snprintf
static std::map<std::string,std::vector<byte>> files;
static std::string writing;
static int writes;
enum { KEYCATCH_UI = 2 };
static int catcher;
static int trap_Key_GetCatcher() { return catcher; }

static void Q_strncpyz(char* out, const char* text, int size)
{
	std::snprintf(out, size, "%s", text);
}

static int trap_FS_FOpenFile(const char* path, int* file, int mode)
{
	*file = 1;
	if (mode == FS_WRITE)
	{
		writing = path;
		files[writing].clear();
		writes++;
		return 0;
	}
	if (files.count(path)) return (int)files[path].size();
	*file = 0;
	return -1;
}

static void trap_FS_Write(const byte* image, int len, int)
{
	files[writing].insert(files[writing].end(), image, image + len);
}

static void trap_FS_FCloseFile(int) {}
static int trap_R_RegisterShaderNoMip(const char* path) { return files.count(path); }

#include <be_ui/shared/be_crosshair_px.h>
#include <be_ui/shared/be_crosshair_cache.h>

static std::map<std::string,std::string> vars;
static void trap_Cvar_VariableStringBuffer(const char* key, char* out, int size)
{
	Q_strncpyz(out, vars[key].c_str(), size);
}

static void UIK_CvarSet(const char* key, const char* value)
{
	vars[key] = value;
}

static void Q_strcat(char* dest, int size, const char* src)
{
	Q_strncpyz(dest + strlen(dest), src, size - (int)strlen(dest));
}

#define Q_strncmp std::strncmp
#ifdef _WIN32
#define Q_stricmp _stricmp
#else
#include <strings.h>
#define Q_stricmp strcasecmp
#endif
#include <be_ui/shared/be_crosshair_preset.h>

TEST_CASE("Crosshair preset import is limited to complete crosshair settings", "[xhair]")
{
	char data[BXH_BYTES];
	for (const auto& field : bxhFields) vars[field.name] = field.initial;
	vars["ch_customCrosshairGap"] = "0.390000";
	vars["ch_customCrosshairDot"] = "1";
	vars["ch_crosshairActionColorHigh"] = "00FF66";
	const auto expected = vars;
	REQUIRE(BXH_EncodePreset(data));
	const std::string saved = data;
	REQUIRE(saved.find('\n') == std::string::npos);
	REQUIRE(saved.find("; seta ") != std::string::npos);
	vars.clear();
	REQUIRE(BXH_DecodePreset(data));
	REQUIRE(vars == expected);
	vars.clear();
	auto legacy = saved;
	for (auto& ch : legacy)
		if (ch == ';') ch = '\n';
	char original[BXH_BYTES];
	char* current[ARRAY_LEN(bxhFields)];
	Q_strncpyz(original, saved.c_str(), sizeof(original));
	REQUIRE(BXH_ParsePreset(original, current));
	auto equivalent = legacy;
	equivalent.replace(equivalent.find("0.390000"), 8, "0.39");
	Q_strncpyz(data, equivalent.c_str(), sizeof(data));
	REQUIRE(BXH_SamePreset(current, data));
	equivalent.replace(equivalent.find("0.39"), 4, "0.40");
	Q_strncpyz(data, equivalent.c_str(), sizeof(data));
	REQUIRE_FALSE(BXH_SamePreset(current, data));
	REQUIRE(vars.empty());
	Q_strncpyz(data, legacy.c_str(), sizeof(data));
	REQUIRE(BXH_DecodePreset(data));
	REQUIRE(vars == expected);
	vars.clear();
	Q_strncpyz(data, (saved + "; seta unrelated \"1\"\n").c_str(), sizeof(data));
	REQUIRE_FALSE(BXH_DecodePreset(data));
	REQUIRE(vars.empty());
	Q_strncpyz(data, saved.substr(0, saved.size() / 2).c_str(), sizeof(data));
	REQUIRE_FALSE(BXH_DecodePreset(data));
	REQUIRE(vars.empty());
	REQUIRE_FALSE(BXH_ValidName("../bad"));
	REQUIRE(BXH_ValidName("crosshair_1"));
}

TEST_CASE("Crosshair masks reuse unchanged layers and existing TGA files", "[xhair]")
{
	beXhairStyle_t s = {};
	s.thickness = 2;
	s.dot = s.dotOutline = s.outline = 1;
	s.dotSize = 4;
	BE_XhairGapShare(&s, 24, 0.25f);
	catcher = KEYCATCH_UI;
	REQUIRE_FALSE(BX_Prepare(&s));
	REQUIRE(writes == 0);
	catcher = 0;
	REQUIRE(BX_Prepare(&s));
	REQUIRE(writes == 4);
	catcher = KEYCATCH_UI;
	for (int size = 6; size < 60; size++)
	{
		s.dotSize = size;
		REQUIRE_FALSE(BX_Prepare(&s));
	}
	s.dotSize = 5;
	REQUIRE_FALSE(BX_Prepare(&s));
	REQUIRE(writes == 4);
	catcher = 0;
	REQUIRE(BX_Prepare(&s));
	REQUIRE(writes == 6);
	s.dotSize--;
	REQUIRE(BX_Prepare(&s));
	REQUIRE(writes == 6);
	for (int thickness = 1; thickness <= 2; thickness++)
	for (int shape = 0; shape < 3; shape++)
	for (int turn = 0; turn < 2; turn++)
	{
		s.thickness = thickness;
		s.shape = BE_XhairShape(shape, turn);
		s.turn = turn;
		BE_XhairGapShare(&s, thickness == 1 ? 14 : 128, 0.1f);
		REQUIRE(BX_Prepare(&s));
		for (const auto& layer : bxLayers)
		{
			REQUIRE(layer.shader);
			const auto& img = files.at(layer.path);
			REQUIRE(img[2] == 10);
			REQUIRE(img[16] == 32);
			REQUIRE(img[17] == 8);
			REQUIRE((img.size() - 18) % 5 == 0);
			int pixels = 0, partial = 0, total = 0;
			bool valid = true;
			for (size_t i = 18; i < img.size(); i += 5)
			{
				int run = (img[i] & 127) + 1;
				if (img[i] < 128 || total % layer.side + run > layer.side ||
				    img[i+1] != 255 || img[i+2] != 255 || img[i+3] != 255) valid = false;
				total += run;
				if (img[i+4] == 255) pixels += run;
				else if (img[i+4]) partial += run;
			}
			REQUIRE(valid);
			REQUIRE(total == layer.side * layer.side);
			REQUIRE(pixels > 0);
			int pass = (int)(&layer - bxLayers);
			if (pass == BE_XHAIR_DOT || pass == BE_XHAIR_DOT_OUTLINE || (!turn && shape != 1))
				REQUIRE(partial == 0);
			else
				REQUIRE(partial > 0);
		}
	}
}
}
