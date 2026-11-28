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

#include "GXIPAFireBrand.h"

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
	std::string chosen;
	const char *existing = getenv("GX_LANGUAGE");
	if (existing && *existing) {
		chosen = existing;
	} else {
		chosen = readIniKey("language");
		if (chosen.empty()) {
			const char *lang = getenv("LANG");
			chosen = (lang && strncmp(lang, "ar", 2) == 0) ? "arabic" : "english";
			writeIniKey("language", chosen.c_str());
		}
		setenv("GX_LANGUAGE", chosen.c_str(), 1);
	}
	// GameText prefers GENERALSX_TEXT_LANGUAGE for .str / CSF packs.
	setenv("GENERALSX_TEXT_LANGUAGE", chosen.c_str(), 1);
}

static void ensureIntroMoviesReady()
{
	// Keep EA logo + sizzle enabled; FFmpeg skips gracefully if files are absent.
	unsetenv("GX_NO_INTRO");
	setenv("GX_PLAY_INTRO", "1", 1);
	const std::string docs = documentsPath();
	if (docs.empty()) {
		return;
	}
	const char *candidates[] = {
		"/Data/Movies",
		"/Movies",
		"/GameData/Data/Movies",
		nullptr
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

// GX_UI_SCALE is percent (101–300). Pick a tap-friendly size from the window's
// short side in points so every iPhone and iPad gets a sensible default.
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
	// Landscape height ≈ shortSide. Compact phones need the largest bump;
	// large iPads are already close to desktop and only need a light bump.
	// Keep phones below the MainMenu.wnd clamp so buttons/logo are not cut off.
	// Softened ~10–15% vs earlier defaults so scaled labels stay inside safe edges.
	if (shortSide <= 380) {
		return 140; // iPhone SE / mini
	}
	if (shortSide <= 430) {
		return 130; // standard iPhones
	}
	if (shortSide <= 500) {
		return 125; // Plus / Max / fold-ish
	}
	if (shortSide <= 750) {
		return 118; // iPad mini / small tablet
	}
	if (shortSide <= 900) {
		return 112; // standard iPad
	}
	return 108; // iPad Pro 12.9-class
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
		// Accept "150" (percent) or legacy "1.5" (multiplier). Ignore "1"/"1.0"
		// so first-boot defaults migrate to the auto device scale.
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
	fprintf(stderr, "INFO: online ready=%d\n", ready);
}

// Returns true to continue into GameMain, false to quit (no Setup dialogs).
bool iOSRunSetupLauncher(SDL_Window *window)
{
	// Bake IPAFire copyright into env + restore branding files from Mach-O.
	GXIPAFireBrand_Install();

	ensureLanguagePacksFromBundle();
	applyDeviceDefaultLanguage();
	ensureIntroMoviesReady();
	applyGraphicsPrefs(window);
	prepareOnline();

	if (!hasGameData()) {
		fprintf(stderr, "INFO: silent boot abort — no game data\n");
		return false;
	}
	fprintf(stderr, "INFO: silent boot → GameMain\n");
	return true;
}

#endif // TARGET_OS_IPHONE
