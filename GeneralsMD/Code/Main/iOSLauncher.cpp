/*
** iOS Setup launcher (MYSOREZ Android Setup parity — Phase 2+)
** SDL message-box flow shown before GameMain(). Sets GX_LANGUAGE and
** surfaces game-data / online / logs / graphics without crashing.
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
#include <sstream>
#include <string>
#include <vector>

extern "C" int GeneralsOnline_iOS_NetworkingReady(void) __attribute__((weak));

static int onlineNetworkingReady()
{
	if (GeneralsOnline_iOS_NetworkingReady) {
		return GeneralsOnline_iOS_NetworkingReady();
	}
	return 0;
}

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

static void ensureLanguagePacksFromBundle()
{
	const std::string docs = documentsPath();
	if (docs.empty()) {
		return;
	}
	// SDL3 returns const char*; ownership still transfers to the caller.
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
			fprintf(stderr, "INFO: installed language pack %s → %s\n", *lp, dst);
		}
	}
	SDL_free(const_cast<char *>(base));
}

static std::string launcherIniPath()
{
	const std::string docs = documentsPath();
	if (docs.empty()) {
		return {};
	}
	return docs + "/gx-launcher.ini";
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

static void applyDeviceDefaultLanguage()
{
	const char *existing = getenv("GX_LANGUAGE");
	if (existing && *existing) {
		return;
	}
	const std::string pref = readIniKey("language");
	if (!pref.empty()) {
		setenv("GX_LANGUAGE", pref.c_str(), 1);
		fprintf(stderr, "INFO: launcher language from pref: %s\n", pref.c_str());
		return;
	}
	const char *lang = getenv("LANG");
	if (lang && strncmp(lang, "ar", 2) == 0) {
		setenv("GX_LANGUAGE", "arabic", 1);
	} else {
		setenv("GX_LANGUAGE", "english", 1);
	}
}

static void saveLanguagePref(const char *lang)
{
	if (!lang) {
		return;
	}
	writeIniKey("language", lang);
	setenv("GX_LANGUAGE", lang, 1);
}

static void applyGraphicsPrefs()
{
	const std::string hz = readIniKey("sim_rate", "30");
	const std::string ui = readIniKey("ui_scale", "1.0");
	setenv("GX_SIM_RATE", hz.c_str(), 1);
	setenv("GX_UI_SCALE", ui.c_str(), 1);
	fprintf(stderr, "INFO: graphics prefs sim_rate=%s ui_scale=%s\n", hz.c_str(), ui.c_str());
}

static int showButtons(SDL_Window *window, const char *title, const char *message,
	const char *btn0, const char *btn1 = nullptr, const char *btn2 = nullptr)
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

static void showLanguageMenu(SDL_Window *window)
{
	const char *cur = getenv("GX_LANGUAGE");
	char msg[768];
	snprintf(msg, sizeof(msg),
		"Current: %s\n\n"
		"EN/AR on this screen. Other MYSOREZ packs "
		"(FR/DE/ES/… ) install into Documents/data/<lang>/ "
		"— set language=<name> in gx-launcher.ini.",
		cur ? cur : "english");
	int c = showButtons(window, "Language / اللغة", msg, "English", "العربية", "More…");
	if (c == 0) {
		saveLanguagePref("english");
	} else if (c == 1) {
		saveLanguagePref("arabic");
	} else {
		int m = showButtons(window, "More languages",
			"Pick a bundled MYSOREZ pack:",
			"French", "German", "Spanish");
		if (m == 0) saveLanguagePref("french");
		else if (m == 1) saveLanguagePref("german");
		else saveLanguagePref("spanish");
		int m2 = showButtons(window, "More languages",
			"Additional packs:",
			"Russian", "Chinese", "Keep current");
		if (m2 == 0) saveLanguagePref("russian");
		else if (m2 == 1) saveLanguagePref("chinese");
	}
}

static void showLogsMenu(SDL_Window *window)
{
	const std::string docs = documentsPath();
	const std::string logPath = docs.empty() ? std::string("generals-stderr.log")
		: docs + "/generals-stderr.log";
	std::ifstream in(logPath, std::ios::binary);
	std::string tail;
	if (!in) {
		tail = "(no log yet — play once to create generals-stderr.log)";
	} else {
		in.seekg(0, std::ios::end);
		std::streamoff sz = in.tellg();
		const std::streamoff maxBytes = 1800;
		if (sz > maxBytes) {
			in.seekg(sz - maxBytes);
		} else {
			in.seekg(0);
		}
		std::ostringstream ss;
		ss << in.rdbuf();
		tail = ss.str();
		if (tail.size() > 1600) {
			tail = "…\n" + tail.substr(tail.size() - 1600);
		}
	}
	char title[128];
	snprintf(title, sizeof(title), "Logs (%s)", logPath.c_str());
	showButtons(window, title, tail.c_str(), "OK", nullptr, nullptr);
}

static void showGraphicsMenu(SDL_Window *window)
{
	const std::string hz = readIniKey("sim_rate", "30");
	const std::string ui = readIniKey("ui_scale", "1.0");
	char msg[512];
	snprintf(msg, sizeof(msg),
		"Sim rate: %s Hz\nUI scale: %s\n\n"
		"These map to GX_SIM_RATE / GX_UI_SCALE for the engine Options path.",
		hz.c_str(), ui.c_str());
	int c = showButtons(window, "Graphics / Sim", msg, "30 Hz", "60 Hz", "UI size");
	if (c == 0) {
		writeIniKey("sim_rate", "30");
	} else if (c == 1) {
		writeIniKey("sim_rate", "60");
	} else {
		int u = showButtons(window, "UI scale", "Interface size:", "1.0", "1.25", "1.5");
		if (u == 0) writeIniKey("ui_scale", "1.0");
		else if (u == 1) writeIniKey("ui_scale", "1.25");
		else writeIniKey("ui_scale", "1.5");
	}
	applyGraphicsPrefs();
}

static void showOnlineMenu(SDL_Window *window)
{
	const int ready = onlineNetworkingReady();
	char msg[768];
	snprintf(msg, sizeof(msg),
		"GeneralsOnline (MYSOREZ) client sources are in this IPA.\n"
		"GameNetworkingSockets ready: %s\n\n"
		"Policy: mobile↔mobile only (no PC cross-play).\n"
		"Sign-in / lobby screens activate when GNS links (SAGE_IOS_GNS).\n\n"
		"Offline campaign, skirmish, and challenge work now.",
		ready ? "YES" : "not yet (scaffolding)");
	showButtons(window, "Multiplayer / Online", msg,
		ready ? "Continue to lobby (WIP)" : "Play Offline", nullptr, nullptr);
}

static bool showHomeMenu(SDL_Window *window)
{
	for (;;) {
		const char *lang = getenv("GX_LANGUAGE");
		char msg[640];
		snprintf(msg, sizeof(msg),
			"Generals ZH Setup (MYSOREZ parity)\n\n"
			"Language: %s\n"
			"Game data: %s\n"
			"Online GNS: %s\n\n"
			"Import *.big via Files → On My iPhone → Generals ZH",
			lang ? lang : "english",
			hasGameData() ? "OK" : "MISSING",
			onlineNetworkingReady() ? "ready" : "scaffolding");
		int c = showButtons(window, "Home", msg, "Play", "Options…", "Quit");
		if (c == 2) {
			return false;
		}
		if (c == 0) {
			if (!hasGameData()) {
				showButtons(window, "No Game Data",
					"Copy your retail Zero Hour *.big files into:\n\n"
					"Files → On My iPhone/iPad → Generals ZH\n\n"
					"Need at least INIZH.big plus base Generals archives "
					"(Textures.big, W3D.big, …).\n\n"
					"Steam app 2732960 — bring your own copy.",
					"OK", nullptr, nullptr);
				continue;
			}
			showOnlineMenu(window);
			showButtons(window, "Ready",
				"Starting Zero Hour…\n\n"
				"Logs: Files → Generals ZH → generals-stderr.log\n"
				"Language packs: Documents/data/<lang>/generals.str",
				"Play", nullptr, nullptr);
			return true;
		}
		// Options submenu
		int o = showButtons(window, "Options", "Setup screens:", "Language", "Logs", "Graphics");
		if (o == 0) showLanguageMenu(window);
		else if (o == 1) showLogsMenu(window);
		else showGraphicsMenu(window);
	}
}

// Returns true to continue into GameMain, false to quit.
bool iOSRunSetupLauncher(SDL_Window *window)
{
	ensureLanguagePacksFromBundle();
	applyDeviceDefaultLanguage();
	applyGraphicsPrefs();
	return showHomeMenu(window);
}

#endif // TARGET_OS_IPHONE
