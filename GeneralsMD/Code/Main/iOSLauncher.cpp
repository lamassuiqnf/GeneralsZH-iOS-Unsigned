/*
** iOS Setup launcher (MYSOREZ Android Setup parity — Phase 2)
** SDL message-box flow shown before GameMain(). Sets GX_LANGUAGE and
** surfaces game-data / online status without crashing.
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

static bool fileReadable(const char *path)
{
	return access(path, R_OK) == 0;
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
	return false;
}

static void ensureLanguagePacksFromBundle()
{
	// Copy bundled Defaults/languages/{arabic,english}/generals.str → Documents/data/<lang>/
	const char *home = getenv("HOME");
	if (!home) {
		return;
	}
	char exePath[1024] = {0};
	uint32_t size = sizeof(exePath);
	// argv0-less: use bundle via SDL
	char *base = SDL_GetBasePath();
	if (!base) {
		return;
	}
	char docs[1024], dataParent[1200];
	snprintf(docs, sizeof(docs), "%s/Documents", home);
	mkdir(docs, 0755);
	snprintf(dataParent, sizeof(dataParent), "%s/data", docs);
	mkdir(dataParent, 0755);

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
		snprintf(dstDir, sizeof(dstDir), "%s/%s", dataParent, *lp);
		mkdir(dstDir, 0755);
		snprintf(dst, sizeof(dst), "%s/generals.str", dstDir);
		if (fileReadable(dst)) {
			continue; // keep user/updated pack
		}
		std::ifstream in(src, std::ios::binary);
		std::ofstream out(dst, std::ios::binary);
		if (in && out) {
			out << in.rdbuf();
			fprintf(stderr, "INFO: installed language pack %s → %s\n", *lp, dst);
		}
	}
	SDL_free(base);
}

static void applyDeviceDefaultLanguage()
{
	const char *existing = getenv("GX_LANGUAGE");
	if (existing && *existing) {
		return;
	}
	// Prefer saved preference
	const char *home = getenv("HOME");
	if (home) {
		char pref[1024];
		snprintf(pref, sizeof(pref), "%s/Documents/gx-launcher.ini", home);
		std::ifstream in(pref);
		std::string line;
		while (std::getline(in, line)) {
			if (line.rfind("language=", 0) == 0) {
				std::string lang = line.substr(9);
				while (!lang.empty() && (lang.back() == '\r' || lang.back() == '\n')) {
					lang.pop_back();
				}
				if (!lang.empty()) {
					setenv("GX_LANGUAGE", lang.c_str(), 1);
					fprintf(stderr, "INFO: launcher language from pref: %s\n", lang.c_str());
					return;
				}
			}
		}
	}
	// Device locale
	const char *lang = getenv("LANG"); // often empty on iOS
	const char *apple = getenv("AppleLanguages"); // may be unset in sandbox
	(void)apple;
	if (lang && (strncmp(lang, "ar", 2) == 0)) {
		setenv("GX_LANGUAGE", "arabic", 1);
	} else {
		setenv("GX_LANGUAGE", "english", 1);
	}
}

static void saveLanguagePref(const char *lang)
{
	const char *home = getenv("HOME");
	if (!home || !lang) {
		return;
	}
	char pref[1024];
	snprintf(pref, sizeof(pref), "%s/Documents/gx-launcher.ini", home);
	std::ofstream out(pref, std::ios::trunc);
	if (out) {
		out << "language=" << lang << "\n";
	}
	setenv("GX_LANGUAGE", lang, 1);
}

static int showButtons(SDL_Window *window, const char *title, const char *message,
	const char *btn0, const char *btn1, const char *btn2)
{
	SDL_MessageBoxButtonData buttons[3];
	int n = 0;
	buttons[n].flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
	buttons[n].buttonID = 0;
	buttons[n].text = btn0;
	++n;
	if (btn1) {
		buttons[n].flags = 0;
		buttons[n].buttonID = 1;
		buttons[n].text = btn1;
		++n;
	}
	if (btn2) {
		buttons[n].flags = SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
		buttons[n].buttonID = 2;
		buttons[n].text = btn2;
		++n;
	}
	SDL_MessageBoxData data = {};
	data.flags = SDL_MESSAGEBOX_INFORMATION;
	data.window = window;
	data.title = title;
	data.message = message;
	data.numbuttons = n;
	data.buttons = buttons;
	int chosen = 0;
	if (!SDL_ShowMessageBox(&data, &chosen)) {
		fprintf(stderr, "WARNING: SDL_ShowMessageBox failed: %s\n", SDL_GetError());
		return 0;
	}
	return chosen;
}

// Returns true to continue into GameMain, false to quit.
bool iOSRunSetupLauncher(SDL_Window *window)
{
	ensureLanguagePacksFromBundle();
	applyDeviceDefaultLanguage();

	// Language picker
	{
		const char *cur = getenv("GX_LANGUAGE");
		char msg[512];
		snprintf(msg, sizeof(msg),
			"Generals ZH Setup\n\n"
			"Current language: %s\n\n"
			"Choose game text language (MYSOREZ packs).\n"
			"Arabic uses RTL shaping.",
			cur ? cur : "english");
		int c = showButtons(window, "Language / اللغة", msg, "English", "العربية", "Keep");
		if (c == 0) {
			saveLanguagePref("english");
		} else if (c == 1) {
			saveLanguagePref("arabic");
		}
	}

	// Game data
	if (!hasGameData()) {
		showButtons(window, "No Game Data",
			"Copy your retail Zero Hour *.big files into:\n\n"
			"Files → On My iPhone/iPad → Generals ZH\n\n"
			"Need at least INIZH.big plus base Generals archives "
			"(Textures.big, W3D.big, …).\n\n"
			"Steam app 2732960 — bring your own copy.",
			"OK", nullptr, nullptr);
		fprintf(stderr, "INFO: launcher abort — no game data\n");
		return false;
	}

	// Online / GeneralsOnline status (Phase 3 scaffolding)
	{
		int c = showButtons(window, "Multiplayer",
			"GeneralsOnline (MYSOREZ) client sources are bundled.\n"
			"iOS GameNetworkingSockets bring-up is in progress.\n\n"
			"Campaign / Skirmish / Challenge work offline now.\n"
			"Online lobby will appear here when Phase 3 networking links.",
			"Play Offline", "Quit", nullptr);
		if (c == 1) {
			return false;
		}
	}

	// Logs hint
	showButtons(window, "Ready",
		"Starting Zero Hour…\n\n"
		"Logs: Files → Generals ZH → generals-stderr.log\n"
		"Language packs: Documents/data/<lang>/generals.str",
		"Play", nullptr, nullptr);

	return true;
}

#endif // TARGET_OS_IPHONE
