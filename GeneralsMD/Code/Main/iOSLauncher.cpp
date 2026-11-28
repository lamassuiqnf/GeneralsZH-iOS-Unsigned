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

static void applyLanguage(const std::string &chosen)
{
	if (chosen.empty()) {
		return;
	}
	writeIniKey("language", chosen.c_str());
	setenv("GX_LANGUAGE", chosen.c_str(), 1);
	setenv("GENERALSX_TEXT_LANGUAGE", chosen.c_str(), 1);
}

static void applyDeviceDefaultLanguage()
{
	std::string chosen;
	const char *existing = getenv("GX_LANGUAGE");
	if (existing && *existing) {
		chosen = existing;
	} else {
		chosen = readIniKey("language");
		if (chosen.empty()) {
			const char *lang = getenv("LANG");
			chosen = (lang && strncmp(lang, "ar", 2) == 0) ? "arabic" : "english";
		}
	}
	applyLanguage(chosen);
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

static void showLanguagePicker(SDL_Window *window)
{
	static const char *langs[] = {
		"english", "arabic", "brazilian", "chinese", "french", "german",
		"indonesian", "korean", "persian", "polish", "russian", "spanish",
		"ukrainian", nullptr
	};
	char body[900];
	snprintf(body, sizeof(body),
		"Current: %s\n\nPick a language pack (installed to Documents/data).",
		readIniKey("language", "english").c_str());
	const int id = showMenu(window, "Language / اللغة", body,
		"English", "Arabic", "More…", "Back");
	if (id == 0) {
		applyLanguage("english");
	} else if (id == 1) {
		applyLanguage("arabic");
	} else if (id == 2) {
		const int id2 = showMenu(window, "More languages",
			"Choose a pack:",
			"French", "German", "Spanish", "Russian", "Chinese");
		const char *pick = nullptr;
		switch (id2) {
		case 0: pick = "french"; break;
		case 1: pick = "german"; break;
		case 2: pick = "spanish"; break;
		case 3: pick = "russian"; break;
		case 4: pick = "chinese"; break;
		default: break;
		}
		if (pick) {
			applyLanguage(pick);
		} else {
			const int id3 = showMenu(window, "More languages",
				"Choose a pack:",
				"Portuguese", "Korean", "Persian", "Polish", "Ukrainian");
			switch (id3) {
			case 0: applyLanguage("brazilian"); break;
			case 1: applyLanguage("korean"); break;
			case 2: applyLanguage("persian"); break;
			case 3: applyLanguage("polish"); break;
			case 4: applyLanguage("ukrainian"); break;
			default: break;
			}
		}
	}
	(void)langs;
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
			"Language: %s\n"
			"Online: %s%s\n"
			"UI scale: %s%% · Sim: %s Hz\n\n"
			"%s",
			hasGameData() ? "ready (INIZH.big found)" : "MISSING — copy *.big to Documents",
			readIniKey("language", "english").c_str(),
			GeneralsOnline_iOS_HasSession() ? "signed in as " : "not signed in",
			GeneralsOnline_iOS_HasSession() ? GeneralsOnline_iOS_SessionDisplayName() : "",
			readIniKey("ui_scale", "130").c_str(),
			readIniKey("sim_rate", "30").c_str(),
			(cc && cc[0]) ? cc : "© IPAFire 2026. All rights reserved.");

		const int id = showMenu(window, "Generals ZH — Setup", home,
			"Launch Game", "Online Account", "Language", "Graphics", "More…");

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
			"Help", "Game Data Help", "Quit", "Back");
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
