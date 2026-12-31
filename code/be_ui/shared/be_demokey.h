/* Shared names for the demo toggle. Cgame can poll key numbers but cannot
   ask the engine for their names. Esc and console keys belong to the engine.
   Wheel pulses can start and end between two polls. */
#ifndef BE_DEMOKEY_H
#define BE_DEMOKEY_H

static const char* BE_DemoKeyName(int key)
{
	static const char* const special[] = {
		"BACKSPACE", "COMMAND", "CAPSLOCK", "POWER", "PAUSE",
		"UPARROW", "DOWNARROW", "LEFTARROW", "RIGHTARROW",
		"ALT", "CTRL", "SHIFT", "INS", "DEL", "PGDN", "PGUP", "HOME", "END"
	};
	static const char* const keypad[] = {
		"KP_HOME", "KP_UPARROW", "KP_PGUP", "KP_LEFTARROW", "KP_5", "KP_RIGHTARROW",
		"KP_END", "KP_DOWNARROW", "KP_PGDN", "KP_ENTER", "KP_INS", "KP_DEL",
		"KP_SLASH", "KP_MINUS", "KP_PLUS", "KP_NUMLOCK", "KP_STAR", "KP_EQUALS"
	};

	if (key == K_TAB) return "TAB";
	if (key == K_ENTER) return "ENTER";
	if (key == K_SPACE) return "SPACE";
	if (key == ';') return "SEMICOLON";
	if (key == '\\') return "BACKSLASH";
	if (key > K_SPACE && key < '~' && key != '`' && key != '"' && !(key >= 'A' && key <= 'Z'))
		return va("%c", key);
	if (key >= K_BACKSPACE && key <= K_END) return special[key - K_BACKSPACE];
	if (key >= K_F1 && key <= K_F15) return va("F%d", key - K_F1 + 1);
	if (key >= K_KP_HOME && key <= K_KP_EQUALS) return keypad[key - K_KP_HOME];
	if (key >= K_MOUSE1 && key <= K_MOUSE5) return va("MOUSE%d", key - K_MOUSE1 + 1);
	if (key >= K_JOY1 && key <= K_JOY32) return va("JOY%d", key - K_JOY1 + 1);
	if (key >= K_AUX1 && key <= K_AUX16) return va("AUX%d", key - K_AUX1 + 1);
	return NULL;
}

static int BE_DemoKeyNumber(const char* name)
{
	int key;

	if (!name[0]) return 0;
	for (key = 1; key < K_LAST_KEY; key++)
	{
		const char* candidate = BE_DemoKeyName(key);
		if (candidate && !Q_stricmp(candidate, name)) return key;
	}
	return 0;
}

#endif
