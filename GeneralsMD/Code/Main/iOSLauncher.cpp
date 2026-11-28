/*
** iOS setup launcher — Android SetupActivity parity (pre-game).
** UIKit dialogs (iOSNativeDialogs.mm) for all Setup UI — nested SDL_ShowMessageBox
** crashed on iOS (especially language pickers). Language uses one single-choice
** list like MYSOREZ AlertDialog.setSingleChoiceItems.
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
#include "iOSNativeDialogs.h"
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

/** Native display names (UIKit lists — Unicode is safe here, unlike SDL buttons). */
static const char *langDisplayName(const char *token)
{
	if (!token || !*token) return "English";
	if (strcmp(token, "arabic") == 0) return "العربية (Arabic)";
	if (strcmp(token, "brazilian") == 0) return "Português (BR)";
	if (strcmp(token, "chinese") == 0) return "中文 (Chinese)";
	if (strcmp(token, "french") == 0) return "Français (French)";
	if (strcmp(token, "german") == 0) return "Deutsch (German)";
	if (strcmp(token, "indonesian") == 0) return "Bahasa Indonesia";
	if (strcmp(token, "interslavic") == 0) return "Medžuslovjansky";
	if (strcmp(token, "korean") == 0) return "한국어 (Korean)";
	if (strcmp(token, "persian") == 0) return "فارسی (Persian)";
	if (strcmp(token, "polish") == 0) return "Polski (Polish)";
	if (strcmp(token, "russian") == 0) return "Русский (Russian)";
	if (strcmp(token, "spanish") == 0) return "Español (Spanish)";
	if (strcmp(token, "ukrainian") == 0) return "Українська (Ukrainian)";
	if (strcmp(token, "english") == 0) return "English";
	return token;
}

static void settleUI()
{
	// Let UIKit finish dismissing the previous controller before presenting again.
	SDL_Delay(350);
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

static int showMenu(SDL_Window * /*window*/, const char *title, const char *body,
	const char *b0, const char *b1 = nullptr, const char *b2 = nullptr,
	const char *b3 = nullptr, const char *b4 = nullptr)
{
	const char *buttons[5];
	int n = 0;
	if (b0) buttons[n++] = b0;
	if (b1) buttons[n++] = b1;
	if (b2) buttons[n++] = b2;
	if (b3) buttons[n++] = b3;
	if (b4) buttons[n++] = b4;
	settleUI();
	return GX_iOS_ActionButtons(title, body, buttons, n, "Cancel");
}

static void showHelp(SDL_Window *window)
{
	(void)window;
	settleUI();
	const char *buttons[] = { "Open Site", "Open Telegram" };
	const int id = GX_iOS_ActionButtons("Help - IPAFire",
		"IPAFire 2026. All rights reserved.\n\n"
		"Support: Telegram @hmdev / ahmrdfff@gmail.com\n"
		"Site: https://ipafire.com\n\n"
		"Copy retail Zero Hour *.big files into Files -> On My iPhone -> Generals ZH\n"
		"(need INIZH.big). Optional: Data/Movies for EA intro.\n\n"
		"Online: Sign In / Sign Up from this Setup launcher first.",
		buttons, 2, "Back");
	if (id == 0) {
		SDL_OpenURL("https://ipafire.com");
	} else if (id == 1) {
		SDL_OpenURL("https://t.me/hmdev");
	}
}

/** One UIKit list — Android/MYSOREZ single-choice language dialog. */
static const char *pickLanguageToken(const char *title, const char *subtitle, const char *current)
{
	static const char *labels[16];
	int count = 0;
	int selected = 0;
	for (int i = 0; kGameLangTokens[i]; ++i) {
		labels[count] = langDisplayName(kGameLangTokens[i]);
		if (current && strcmp(current, kGameLangTokens[i]) == 0) {
			selected = count;
		}
		++count;
	}
	settleUI();
	const int pick = GX_iOS_PickList(title, subtitle, labels, count, selected);
	if (pick < 0 || pick >= count) {
		return nullptr;
	}
	return kGameLangTokens[pick];
}

static void showLanguagePicker(SDL_Window *window)
{
	(void)window;
	char body[900];
	snprintf(body, sizeof(body),
		"Same as Android / MYSOREZ Setup:\n\n"
		"Menu / popup language: %s\n"
		"Game text language: %s\n\n"
		"Menu language = Setup dialogs.\n"
		"Game text = in-game UI strings (takes effect on next Launch).",
		langDisplayName(readIniKey("menu_language", "english").c_str()),
		langDisplayName(readIniKey("game_text", "english").c_str()));

	settleUI();
	const char *choiceButtons[] = { "Menu / popup language", "Game text language" };
	const int id = GX_iOS_ActionButtons(L("lang_title"), body, choiceButtons, 2, "Back");
	if (id == 0) {
		const char *pick = pickLanguageToken(
			"Menu / popup language",
			"Language for Setup screens and launcher popups.",
			readIniKey("menu_language", "english").c_str());
		if (pick) {
			applyMenuLanguage(pick);
			char msg[384];
			snprintf(msg, sizeof(msg), "Menu / popup language set to:\n%s", langDisplayName(pick));
			settleUI();
			GX_iOS_Alert(L("lang_title"), msg);
		}
	} else if (id == 1) {
		const char *pick = pickLanguageToken(
			"Game text language",
			"In-game string tables (generals.str / CSF packs).\n"
			"Launch Game again after changing so text reloads.",
			readIniKey("game_text", "english").c_str());
		if (pick) {
			applyGameTextLanguage(pick);
			char msg[448];
			snprintf(msg, sizeof(msg),
				"Game text language set to:\n%s\n\n"
				"Tap Launch Game (or restart) so string tables reload.",
				langDisplayName(pick));
			settleUI();
			GX_iOS_Alert(L("lang_title"), msg);
		}
	}
}

static void showGraphicsPicker(SDL_Window *window)
{
	char body[512];
	snprintf(body, sizeof(body),
		"Sim rate: %s Hz\nUI scale: %s%%\n\n"
		"Matches Android Graphics / Interface prefs (gx-launcher.ini).",
		readIniKey("sim_rate", "30").c_str(),
		readIniKey("ui_scale", "130").c_str());
	const char *buttons[] = { "30 Hz", "60 Hz", "UI Auto", "UI Larger" };
	settleUI();
	const int id = GX_iOS_ActionButtons("Graphics / Interface", body, buttons, 4, "Back");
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
	if (id >= 0) {
		applyGraphicsPrefs(window);
	}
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
		settleUI();
		const char *buttons[] = { "Sign Out", "Sign In Again" };
		const int id = GX_iOS_ActionButtons("GeneralsOnline Account", body, buttons, 2, "OK");
		if (id == 0) {
			GeneralsOnline_iOS_SignOut();
			settleUI();
			GX_iOS_Alert("GeneralsOnline", "Signed out.");
		} else if (id == 1) {
			GeneralsOnline_iOS_SignOut();
			settleUI();
			GeneralsOnline_iOS_RunDeviceCodeLogin(window);
		}
	} else {
		snprintf(body, sizeof(body),
			"Not signed in.\n\n"
			"Sign In or Sign Up on the website (device code in Safari),\n"
			"then return here. This matches the Android Online Account flow.");
		settleUI();
		const char *buttons[] = { "Sign In / Sign Up" };
		const int id = GX_iOS_ActionButtons("GeneralsOnline Account", body, buttons, 1, "Back");
		if (id == 0) {
			settleUI();
			GeneralsOnline_iOS_RunDeviceCodeLogin(window);
		}
	}
}

static void showDataHelp(SDL_Window *window)
{
	(void)window;
	settleUI();
	GX_iOS_Alert("Game Data",
		"This app is the engine only.\n\n"
		"Copy your retail Zero Hour *.big files into:\n"
		"Files -> On My iPhone/iPad -> Generals ZH\n\n"
		"Required: INIZH.big (+ base Generals archives).\n"
		"Optional: Data/Movies for EA logo / sizzle intro.\n\n"
		"IPAFire 2026");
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
		char home[1600];
		const char *cc = getenv("GX_STORE_COPYRIGHT");
		snprintf(home, sizeof(home),
			"Generals ZH Setup (Android-style)\n\n"
			"Data: %s\n"
			"Menu language: %s\n"
			"Game text: %s\n"
			"Online: %s%s\n"
			"UI scale: %s%% / Sim: %s Hz\n\n"
			"%s",
			hasGameData() ? "ready (INIZH.big found)" : "MISSING - copy *.big to Documents",
			langDisplayName(readIniKey("menu_language", "english").c_str()),
			langDisplayName(readIniKey("game_text", "english").c_str()),
			GeneralsOnline_iOS_HasSession() ? "signed in as " : "not signed in",
			GeneralsOnline_iOS_HasSession() ? GeneralsOnline_iOS_SessionDisplayName() : "",
			readIniKey("ui_scale", "130").c_str(),
			readIniKey("sim_rate", "30").c_str(),
			(cc && cc[0]) ? cc : "IPAFire 2026. All rights reserved.");

		settleUI();
		const char *homeButtons[] = {
			"Launch Game", "Online Account", "Language", "Graphics", "More"
		};
		const int id = GX_iOS_ActionButtons(L("setup_title"), home, homeButtons, 5, "Quit");

		if (id == 0) {
			if (!hasGameData()) {
				showDataHelp(window);
				continue;
			}
			applyGraphicsPrefs(window);
			applyDeviceDefaultLanguage();
			fprintf(stderr, "INFO: setup launcher -> GameMain\n");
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
		if (id == 4) {
			settleUI();
			const char *moreButtons[] = { "Help", "Game Data Help" };
			const int more = GX_iOS_ActionButtons("More",
				"Help, data instructions, or return to Setup.",
				moreButtons, 2, "Back");
			if (more == 0) {
				showHelp(window);
			} else if (more == 1) {
				showDataHelp(window);
			}
			continue;
		}
		// Quit (cancel)
		fprintf(stderr, "INFO: setup launcher quit\n");
		return false;
	}
}

#endif // TARGET_OS_IPHONE
