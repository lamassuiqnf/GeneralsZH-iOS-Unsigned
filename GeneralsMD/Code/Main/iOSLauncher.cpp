/*
** iOS setup launcher — Android SetupActivity parity (pre-game).
** Tabs via SDL message boxes: Home / Online / Language / Graphics / Help,
** then Launch Game into GameMain when retail data is present.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include <SDL3/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/stat.h>
#include <fstream>
#include <string>
#include <vector>

#include "GXIPAFireBrand.h"
#include "GameNetwork/GeneralsOnline/GeneralsOnline_iOSLauncherAuth.h"

extern "C" int GeneralsOnline_iOS_NetworkingReady(void) __attribute__((weak));
extern "C" void GeneralsOnline_iOS_ApplyStunTurnHints(void) __attribute__((weak));

static bool fileReadable(const char *path)
{
	return access(path, R_OK) == 0;
}

static std::string documentsPath()
{
	const char *home = getenv("HOME");
	if (!home) {
		return {};
	}
	return std::string(home) + "/Documents";
}

static bool hasGameData()
{
	static const char *const markers[] = {
		"INIZH.big", "INIZH.BIG", "inizh.big",
		"ZH_Generals/INIZH.big", "Data/INIZH.big",
		nullptr
	};
	for (const char *const *p = markers; *p; ++p) {
		if (fileReadable(*p)) {
			return true;
		}
	}
	const std::string docs = documentsPath();
	if (!docs.empty()) {
		for (const char *const *p = markers; *p; ++p) {
			const std::string full = docs + "/" + *p;
			if (fileReadable(full.c_str())) {
				return true;
			}
		}
	}
	return false;
}

static std::string launcherIniPath()
{
	const std::string docs = documentsPath();
	if (docs.empty()) {
		return {};
	}
	return docs + "/gx-launcher.ini";
}

static std::string readIniKey(const char *key, const char *fallback = "")
{
	const std::string path = launcherIniPath();
	if (path.empty() || !key) {
		return fallback ? fallback : "";
	}
	std::ifstream in(path);
	std::string line;
	const std::string prefix = std::string(key) + "=";
	while (std::getline(in, line)) {
		if (line.rfind(prefix, 0) == 0) {
			std::string val = line.substr(prefix.size());
			while (!val.empty() && (val.back() == '\r' || val.back() == '\n')) {
				val.pop_back();
			}
			return val;
		}
	}
	return fallback ? fallback : "";
}

static void writeIniKey(const char *key, const char *value)
{
	const std::string path = launcherIniPath();
	if (path.empty() || !key || !value) {
		return;
	}
	std::vector<std::string> lines;
	{
		std::ifstream in(path);
		std::string line;
		while (std::getline(in, line)) {
			if (line.rfind(std::string(key) + "=", 0) == 0) {
				continue;
			}
			if (!line.empty()) {
				lines.push_back(line);
			}
		}
	}
	lines.push_back(std::string(key) + "=" + value);
	std::ofstream out(path, std::ios::trunc);
	for (const auto &l : lines) {
		out << l << "\n";
	}
}

static void ensureLanguagePacksFromBundle()
{
	const std::string docs = documentsPath();
	if (docs.empty()) {
		return;
	}
	const char *base = SDL_GetBasePath();
	if (!base) {
		return;
	}
	mkdir(docs.c_str(), 0755);
	const std::string dataParent = docs + "/data";
	mkdir(dataParent.c_str(), 0755);

	static const char *langs[] = {
		"arabic", "brazilian", "chinese", "french", "german", "indonesian",
		"interslavic", "korean", "persian", "polish", "russian", "spanish",
		"ukrainian", nullptr
	};
	for (const char *const *lp = langs; *lp; ++lp) {
		char src[1200], dstDir[1200], dst[1200];
		snprintf(src, sizeof(src), "%sDefaults/languages/%s/generals.str", base, *lp);
		if (!fileReadable(src)) {
			snprintf(src, sizeof(src), "%slanguages/%s/generals.str", base, *lp);
		}
		if (!fileReadable(src)) {
			continue;
		}
		snprintf(dstDir, sizeof(dstDir), "%s/%s", dataParent.c_str(), *lp);
		mkdir(dstDir, 0755);
		snprintf(dst, sizeof(dst), "%s/generals.str", dstDir);
		if (fileReadable(dst)) {
			continue;
		}
		std::ifstream in(src, std::ios::binary);
		std::ofstream out(dst, std::ios::binary);
		if (in && out) {
			out << in.rdbuf();
			fprintf(stderr, "INFO: installed language pack %s\n", *lp);
		}
	}
	SDL_free(const_cast<char *>(base));
}

// MYSOREZ / Android LocaleHelper parity:
// - menu_language  → Setup / popup dialogs (GX_MENU_LANGUAGE)
// - game_text      → in-game string tables (GENERALSX_TEXT_LANGUAGE + game_language.cfg)
// Never put non-ASCII in SDL_MessageBox button titles (iOS crash).

static const char *kGameLangTokens[] = {
	"english", "arabic", "brazilian", "chinese", "french", "german",
	"indonesian", "interslavic", "korean", "persian", "polish",
	"russian", "spanish", "ukrainian", nullptr
};

static const char *langDisplayAscii(const char *token)
{
	if (!token || !*token) return "English";
	if (strcmp(token, "arabic") == 0) return "Arabic";
	if (strcmp(token, "brazilian") == 0) return "Portuguese (BR)";
	if (strcmp(token, "chinese") == 0) return "Chinese";
	if (strcmp(token, "french") == 0) return "French";
	if (strcmp(token, "german") == 0) return "German";
	if (strcmp(token, "indonesian") == 0) return "Indonesian";
	if (strcmp(token, "interslavic") == 0) return "Interslavic";
	if (strcmp(token, "korean") == 0) return "Korean";
	if (strcmp(token, "persian") == 0) return "Persian";
	if (strcmp(token, "polish") == 0) return "Polish";
	if (strcmp(token, "russian") == 0) return "Russian";
	if (strcmp(token, "spanish") == 0) return "Spanish";
	if (strcmp(token, "ukrainian") == 0) return "Ukrainian";
	return "English";
}

static std::string gameLanguageCfgPath()
{
	const std::string docs = documentsPath();
	return docs.empty() ? std::string() : docs + "/game_language.cfg";
}

static void writeGameLanguageCfg(const std::string &token)
{
	const std::string path = gameLanguageCfgPath();
	if (path.empty() || token.empty()) {
		return;
	}
	FILE *f = fopen(path.c_str(), "w");
	if (!f) {
		return;
	}
	fprintf(f, "%s\n", token.c_str());
	fclose(f);
}

static std::string readGameLanguageCfg()
{
	const std::string path = gameLanguageCfgPath();
	if (path.empty()) {
		return {};
	}
	FILE *f = fopen(path.c_str(), "r");
	if (!f) {
		return {};
	}
	char buf[128] = {0};
	if (!fgets(buf, sizeof(buf), f)) {
		fclose(f);
		return {};
	}
	fclose(f);
	size_t n = strlen(buf);
	while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ')) {
		buf[--n] = '\0';
	}
	return buf;
}

static void applyMenuLanguage(const std::string &token)
{
	std::string t = token.empty() ? "english" : token;
	writeIniKey("menu_language", t.c_str());
	// Legacy key some builds still read for launcher UI.
	writeIniKey("language", t.c_str());
	setenv("GX_MENU_LANGUAGE", t.c_str(), 1);
	setenv("GX_LANGUAGE", t.c_str(), 1);
}

static void applyGameTextLanguage(const std::string &token)
{
	std::string t = token.empty() ? "english" : token;
	writeIniKey("game_text", t.c_str());
	writeGameLanguageCfg(t);
	setenv("GENERALSX_TEXT_LANGUAGE", t.c_str(), 1);
	setenv("CNC_ZH_LANGUAGE", t.c_str(), 1);
}

static void applyDeviceDefaultLanguage()
{
	// Menu / popup language (Setup dialogs).
	std::string menu = readIniKey("menu_language");
	if (menu.empty()) {
		menu = readIniKey("language"); // migrate older single-key installs
	}
	if (menu.empty()) {
		const char *lang = getenv("LANG");
		menu = (lang && strncmp(lang, "ar", 2) == 0) ? "arabic" : "english";
	}
	applyMenuLanguage(menu);

	// Game text language — independent (Android LocaleHelper.PREF_GAME_TEXT_TOKEN).
	std::string game = readIniKey("game_text");
	if (game.empty()) {
		game = readGameLanguageCfg();
	}
	if (game.empty()) {
		game = "english";
	}
	applyGameTextLanguage(game);
}

// Setup / popup strings for the chosen menu language (ASCII-safe where needed).
static const char *L(const char *key)
{
	const std::string menu = readIniKey("menu_language", "english");
	const bool ar = (menu == "arabic");
	const bool ru = (menu == "russian");
	if (strcmp(key, "setup_title") == 0) {
		if (ar) return "Generals ZH — Setup";
		if (ru) return "Generals ZH — Setup";
		return "Generals ZH — Setup";
	}
	if (strcmp(key, "lang_title") == 0) return "Language";
	if (strcmp(key, "menu_lang") == 0) return "Menu / popup language";
	if (strcmp(key, "game_lang") == 0) return "Game text language";
	if (strcmp(key, "back") == 0) return "Back";
	if (strcmp(key, "ok") == 0) return "OK";
	(void)ar; (void)ru;
	return key;
}

static void ensureIntroMoviesReady()
{
	unsetenv("GX_NO_INTRO");
	setenv("GX_PLAY_INTRO", "1", 1);
	const std::string docs = documentsPath();
	if (docs.empty()) {
		return;
	}
	const char *candidates[] = {
		"/Data/Movies", "/Movies", "/GameData/Data/Movies", nullptr
	};
	bool found = false;
	for (const char *const *c = candidates; *c; ++c) {
		const std::string dir = docs + *c;
		if (access(dir.c_str(), R_OK) == 0) {
			found = true;
			fprintf(stderr, "INFO: intro Movies folder present: %s\n", dir.c_str());
			break;
		}
	}
	if (!found) {
		fprintf(stderr,
			"INFO: no Data/Movies yet — copy retail EALogo/Sizzle with *.big files "
			"for the launch intro (same as Android)\n");
	}
}

static int autoUiScalePercent(SDL_Window *window)
{
	int ptW = 0, ptH = 0;
	if (window) {
		SDL_GetWindowSize(window, &ptW, &ptH);
	}
	if (ptW <= 0 || ptH <= 0) {
		return 150;
	}
	const int shortSide = (ptW < ptH) ? ptW : ptH;
	if (shortSide <= 380) return 140;
	if (shortSide <= 430) return 130;
	if (shortSide <= 500) return 125;
	if (shortSide <= 750) return 118;
	if (shortSide <= 900) return 112;
	return 108;
}

static int resolveUiScalePercent(SDL_Window *window)
{
	const char *env = getenv("GX_UI_SCALE");
	if (env && *env) {
		const int fromEnv = atoi(env);
		if (fromEnv > 100 && fromEnv <= 300) {
			return fromEnv;
		}
	}
	const std::string pref = readIniKey("ui_scale");
	if (!pref.empty()) {
		if (pref.find('.') != std::string::npos) {
			const float mul = static_cast<float>(atof(pref.c_str()));
			if (mul > 1.01f && mul <= 3.0f) {
				return static_cast<int>(mul * 100.0f + 0.5f);
			}
		} else {
			const int pct = atoi(pref.c_str());
			if (pct > 100 && pct <= 300) {
				return pct;
			}
		}
	}
	return autoUiScalePercent(window);
}

static void applyGraphicsPrefs(SDL_Window *window)
{
	const std::string hz = readIniKey("sim_rate", "30");
	setenv("GX_SIM_RATE", hz.c_str(), 1);

	const int uiPercent = resolveUiScalePercent(window);
	char uiBuf[16];
	snprintf(uiBuf, sizeof(uiBuf), "%d", uiPercent);
	setenv("GX_UI_SCALE", uiBuf, 1);
	writeIniKey("ui_scale", uiBuf);
	fprintf(stderr, "INFO: GX_UI_SCALE=%s%% (device-aware interface scale)\n", uiBuf);
}

static void prepareOnline()
{
	if (GeneralsOnline_iOS_ApplyStunTurnHints) {
		GeneralsOnline_iOS_ApplyStunTurnHints();
	}
	const int ready = (GeneralsOnline_iOS_NetworkingReady
		? GeneralsOnline_iOS_NetworkingReady() : 0);
	setenv("GX_ONLINE_READY", ready ? "1" : "0", 1);
	GeneralsOnline_iOS_TryRefreshSession();
	fprintf(stderr, "INFO: online ready=%d hasSession=%d\n",
		ready, GeneralsOnline_iOS_HasSession());
}

static int showMenu(SDL_Window *window, const char *title, const char *body,
	const char *b0, const char *b1 = nullptr, const char *b2 = nullptr,
	const char *b3 = nullptr, const char *b4 = nullptr)
{
	SDL_MessageBoxButtonData buttons[5];
	int n = 0;
	buttons[n++] = { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, b0 };
	if (b1) buttons[n++] = { 0, 1, b1 };
	if (b2) buttons[n++] = { 0, 2, b2 };
	if (b3) buttons[n++] = { 0, 3, b3 };
	if (b4) buttons[n++] = { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 4, b4 };
	const SDL_MessageBoxData data = {
		SDL_MESSAGEBOX_INFORMATION, window, title, body, n, buttons, nullptr
	};
	int id = 0;
	if (!SDL_ShowMessageBox(&data, &id)) {
		return -1;
	}
	return id;
}

static void showHelp(SDL_Window *window)
{
	const int id = showMenu(window, "Help — IPAFire",
		"© IPAFire 2026. All rights reserved.\n\n"
		"Support: Telegram @hmdev · ahmrdfff@gmail.com\n"
		"Site: https://ipafire.com\n\n"
		"Copy retail Zero Hour *.big files into Files → On My iPhone → Generals ZH\n"
		"(need INIZH.big). Optional: Data/Movies for EA intro.\n\n"
		"Online: Sign In / Sign Up from this Setup launcher first.",
		"Open Site", "Open Telegram", "Back");
	if (id == 0) {
		SDL_OpenURL("https://ipafire.com");
	} else if (id == 1) {
		SDL_OpenURL("https://t.me/hmdev");
	}
}

// ASCII-only button labels — non-ASCII SDL_MessageBox buttons crash on iOS.
static const char *pickLanguageToken(SDL_Window *window, const char *title, const char *current)
{
	char body[700];
	snprintf(body, sizeof(body),
		"%s\n\nCurrent: %s\n\n"
		"Button labels are English (ASCII) to avoid an iOS dialog crash.\n"
		"The chosen pack still applies fully.",
		title, langDisplayAscii(current));
	const int id = showMenu(window, title, body,
		"English", "Arabic", "More...", "Back");
	if (id == 0) return "english";
	if (id == 1) return "arabic";
	if (id != 2) return nullptr;

	const int id2 = showMenu(window, title,
		"Choose a language:",
		"French", "German", "Spanish", "Russian", "Chinese");
	switch (id2) {
	case 0: return "french";
	case 1: return "german";
	case 2: return "spanish";
	case 3: return "russian";
	case 4: return "chinese";
	default: break;
	}

	const int id3 = showMenu(window, title,
		"Choose a language:",
		"Portuguese", "Korean", "Persian", "Polish", "Ukrainian");
	switch (id3) {
	case 0: return "brazilian";
	case 1: return "korean";
	case 2: return "persian";
	case 3: return "polish";
	case 4: return "ukrainian";
	default: break;
	}

	const int id4 = showMenu(window, title,
		"Choose a language:",
		"Indonesian", "Interslavic", "Back");
	if (id4 == 0) return "indonesian";
	if (id4 == 1) return "interslavic";
	return nullptr;
}

static void showLanguagePicker(SDL_Window *window)
{
	char body[800];
	snprintf(body, sizeof(body),
		"Android / MYSOREZ parity — two separate settings:\n\n"
		"Menu / popup language: %s\n"
		"Game text language: %s\n\n"
		"Menu language affects Setup dialogs.\n"
		"Game text affects in-game UI strings (restart after change).",
		langDisplayAscii(readIniKey("menu_language", "english").c_str()),
		langDisplayAscii(readIniKey("game_text", "english").c_str()));
	const int id = showMenu(window, L("lang_title"), body,
		"Menu language", "Game text", "Back");
	if (id == 0) {
		const char *pick = pickLanguageToken(window, L("menu_lang"),
			readIniKey("menu_language", "english").c_str());
		if (pick) {
			applyMenuLanguage(pick);
			char msg[256];
			snprintf(msg, sizeof(msg), "Menu / popup language set to %s.", langDisplayAscii(pick));
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, L("lang_title"), msg, window);
		}
	} else if (id == 1) {
		const char *pick = pickLanguageToken(window, L("game_lang"),
			readIniKey("game_text", "english").c_str());
		if (pick) {
			applyGameTextLanguage(pick);
			char msg[320];
			snprintf(msg, sizeof(msg),
				"Game text language set to %s.\n\n"
				"Launch Game (or restart) so string tables reload.",
				langDisplayAscii(pick));
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, L("lang_title"), msg, window);
		}
	}
	(void)kGameLangTokens;
}

static void showGraphicsPicker(SDL_Window *window)
{
	char body[512];
	snprintf(body, sizeof(body),
		"Sim rate: %s Hz\nUI scale: %s%%\n\n"
		"Match Android Graphics / Interface prefs written to gx-launcher.ini.",
		readIniKey("sim_rate", "30").c_str(),
		readIniKey("ui_scale", "130").c_str());
	const int id = showMenu(window, "Graphics / Interface", body,
		"30 Hz", "60 Hz", "UI Auto", "UI Larger", "Back");
	if (id == 0) {
		writeIniKey("sim_rate", "30");
		setenv("GX_SIM_RATE", "30", 1);
	} else if (id == 1) {
		writeIniKey("sim_rate", "60");
		setenv("GX_SIM_RATE", "60", 1);
	} else if (id == 2) {
		char buf[16];
		snprintf(buf, sizeof(buf), "%d", autoUiScalePercent(window));
		writeIniKey("ui_scale", buf);
		setenv("GX_UI_SCALE", buf, 1);
	} else if (id == 3) {
		writeIniKey("ui_scale", "150");
		setenv("GX_UI_SCALE", "150", 1);
	}
	applyGraphicsPrefs(window);
}

static void showOnlineMenu(SDL_Window *window)
{
	char body[700];
	if (GeneralsOnline_iOS_HasSession()) {
		snprintf(body, sizeof(body),
			"Signed in as %s.\n\n"
			"Online multiplayer uses GeneralsOnline (playgenerals.online).\n"
			"Sign In / Sign Up happen here — same as the Android launcher.\n"
			"Then Launch Game and tap Online in the main menu.",
			GeneralsOnline_iOS_SessionDisplayName());
		const int id = showMenu(window, "GeneralsOnline Account", body,
			"OK", "Sign Out", "Sign In Again");
		if (id == 1) {
			GeneralsOnline_iOS_SignOut();
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "GeneralsOnline",
				"Signed out.", window);
		} else if (id == 2) {
			GeneralsOnline_iOS_SignOut();
			GeneralsOnline_iOS_RunDeviceCodeLogin(window);
		}
	} else {
		snprintf(body, sizeof(body),
			"Not signed in.\n\n"
			"Sign In or Sign Up on the website (device code in Safari),\n"
			"then return here. This matches the Android Online Account flow.");
		const int id = showMenu(window, "GeneralsOnline Account", body,
			"Sign In / Sign Up", "Back");
		if (id == 0) {
			GeneralsOnline_iOS_RunDeviceCodeLogin(window);
		}
	}
}

static void showDataHelp(SDL_Window *window)
{
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Game Data",
		"This app is the engine only.\n\n"
		"Copy your retail Zero Hour *.big files into:\n"
		"Files → On My iPhone/iPad → Generals ZH\n\n"
		"Required: INIZH.big (+ base Generals archives).\n"
		"Optional: Data/Movies for EA logo / sizzle intro.\n\n"
		"© IPAFire 2026",
		window);
}

// Returns true to continue into GameMain, false to quit.
bool iOSRunSetupLauncher(SDL_Window *window)
{
	GXIPAFireBrand_Install();
	ensureLanguagePacksFromBundle();
	applyDeviceDefaultLanguage();
	ensureIntroMoviesReady();
	applyGraphicsPrefs(window);
	prepareOnline();

	SDL_ShowWindow(window);

	for (;;) {
		char home[1100];
		const char *cc = getenv("GX_STORE_COPYRIGHT");
		snprintf(home, sizeof(home),
			"Generals ZH Setup (Android-style)\n\n"
			"Data: %s\n"
			"Menu language: %s\n"
			"Game text: %s\n"
			"Online: %s%s\n"
			"UI scale: %s%% · Sim: %s Hz\n\n"
			"%s",
			hasGameData() ? "ready (INIZH.big found)" : "MISSING — copy *.big to Documents",
			langDisplayAscii(readIniKey("menu_language", "english").c_str()),
			langDisplayAscii(readIniKey("game_text", "english").c_str()),
			GeneralsOnline_iOS_HasSession() ? "signed in as " : "not signed in",
			GeneralsOnline_iOS_HasSession() ? GeneralsOnline_iOS_SessionDisplayName() : "",
			readIniKey("ui_scale", "130").c_str(),
			readIniKey("sim_rate", "30").c_str(),
			(cc && cc[0]) ? cc : "IPAFire 2026. All rights reserved.");

		const int id = showMenu(window, L("setup_title"), home,
			"Launch Game", "Online Account", "Language", "Graphics", "More...");

		if (id == 0) {
			if (!hasGameData()) {
				showDataHelp(window);
				continue;
			}
			applyGraphicsPrefs(window);
			fprintf(stderr, "INFO: setup launcher → GameMain\n");
			return true;
		}
		if (id == 1) {
			showOnlineMenu(window);
			continue;
		}
		if (id == 2) {
			showLanguagePicker(window);
			continue;
		}
		if (id == 3) {
			showGraphicsPicker(window);
			continue;
		}
		// More…
		const int more = showMenu(window, "More",
			"Help, data instructions, or exit Setup.",
			"Help", "Game Data Help", "Quit", "Back"); // ASCII labels only
		if (more == 0) {
			showHelp(window);
		} else if (more == 1) {
			showDataHelp(window);
		} else if (more == 2) {
			fprintf(stderr, "INFO: setup launcher quit\n");
			return false;
		}
	}
}

#endif // TARGET_OS_IPHONE
