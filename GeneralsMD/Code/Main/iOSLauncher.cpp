/*
** iOS boot helper — silent start (no Setup dialogs).
** Applies language from locale / gx-launcher.ini, installs language packs,
** then continues into GameMain when game data is present.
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

static void applyDeviceDefaultLanguage()
{
	const char *existing = getenv("GX_LANGUAGE");
	if (existing && *existing) {
		return;
	}
	const std::string pref = readIniKey("language");
	if (!pref.empty()) {
		setenv("GX_LANGUAGE", pref.c_str(), 1);
		return;
	}
	const char *lang = getenv("LANG");
	const char *chosen = (lang && strncmp(lang, "ar", 2) == 0) ? "arabic" : "english";
	setenv("GX_LANGUAGE", chosen, 1);
	writeIniKey("language", chosen);
}

static void applyGraphicsPrefs()
{
	const std::string hz = readIniKey("sim_rate", "30");
	const std::string ui = readIniKey("ui_scale", "1.0");
	setenv("GX_SIM_RATE", hz.c_str(), 1);
	setenv("GX_UI_SCALE", ui.c_str(), 1);
}

static void prepareOnline()
{
	if (GeneralsOnline_iOS_ApplyStunTurnHints) {
		GeneralsOnline_iOS_ApplyStunTurnHints();
	}
	const int ready = (GeneralsOnline_iOS_NetworkingReady
		? GeneralsOnline_iOS_NetworkingReady() : 0);
	setenv("GX_ONLINE_READY", ready ? "1" : "0", 1);
	fprintf(stderr, "INFO: online ready=%d\n", ready);
}

// Returns true to continue into GameMain, false to quit (no Setup dialogs).
bool iOSRunSetupLauncher(SDL_Window *window)
{
	(void)window;
	ensureLanguagePacksFromBundle();
	applyDeviceDefaultLanguage();
	applyGraphicsPrefs();
	prepareOnline();

	if (!hasGameData()) {
		fprintf(stderr, "INFO: silent boot abort — no game data\n");
		return false;
	}
	fprintf(stderr, "INFO: silent boot → GameMain\n");
	return true;
}

#endif // TARGET_OS_IPHONE
