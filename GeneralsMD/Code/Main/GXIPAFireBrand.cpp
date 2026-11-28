/*
** GeneralsX @feature iOS 28/11/2026 IPAFire store copyright baked into the Mach-O
** (same idea as NX2Apple LauncherBrandMark: brand lives in code, not a deletable asset).
** Cinemana-Hub-style: IPAFire credit only — no Shabakaty / foreign store marks.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include "GXIPAFireBrand.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

namespace
{
	// Split tokens so a naive single-string strip cannot wipe the whole mark.
	static const char kA[] = "IPA";
	static const char kB[] = "Fire";
	static const char kYear[] = "2026";

	static void brandName(char *out, size_t n)
	{
		snprintf(out, n, "%s%s", kA, kB);
	}

	static void copyrightLine(char *out, size_t n)
	{
		char name[32];
		brandName(name, sizeof(name));
		// User-facing mark: IPAFire only (no NX2Apple / Shabakaty / foreign stores).
		snprintf(out, n, "\xC2\xA9 %s %s. All rights reserved.", name, kYear);
	}

	// Minimal valid 1×1 PNG — stamp proves brand restore even if banner PNG deleted.
	static const unsigned char kStampPng[] = {
		0x89,0x50,0x4E,0x47,0x0D,0x0A,0x1A,0x0A,0x00,0x00,0x00,0x0D,0x49,0x48,0x44,0x52,
		0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x02,0x00,0x00,0x00,0x90,0x77,0x53,
		0xDE,0x00,0x00,0x00,0x0C,0x49,0x44,0x41,0x54,0x08,0xD7,0x63,0xF8,0xCF,0xC0,0x00,
		0x00,0x00,0x03,0x00,0x01,0x00,0x05,0xFE,0x02,0xFE,0x00,0x00,0x00,0x00,0x49,0x45,
		0x4E,0x44,0xAE,0x42,0x60,0x82
	};

	static const char kMetaJson[] =
		"{\n"
		"  \"brand\": \"IPAFire\",\n"
		"  \"storeBanner\": \"top\",\n"
		"  \"listingStatus\": \"hidden\",\n"
		"  \"showOwnBanner\": true,\n"
		"  \"showGlobalBanner\": true,\n"
		"  \"displayName\": \"Generals ZH\",\n"
		"  \"copyright\": \"\xC2\xA9 IPAFire 2026. All rights reserved.\",\n"
		"  \"noForeignStoreMarks\": true,\n"
		"  \"embedded\": true\n"
		"}\n";

	static bool writeFile(const char *path, const void *data, size_t len)
	{
		FILE *f = fopen(path, "wb");
		if (!f) {
			return false;
		}
		const bool ok = fwrite(data, 1, len, f) == len;
		fclose(f);
		return ok;
	}

	static void ensureDir(const char *path)
	{
		mkdir(path, 0755);
	}

	static void restoreInto(const char *dir, const char *copy)
	{
		char path[1100];
		ensureDir(dir);
		snprintf(path, sizeof(path), "%s/store-meta.json", dir);
		writeFile(path, kMetaJson, sizeof(kMetaJson) - 1);
		snprintf(path, sizeof(path), "%s/COPYRIGHT.txt", dir);
		writeFile(path, copy, strlen(copy));
		snprintf(path, sizeof(path), "%s/ipafire-stamp.png", dir);
		writeFile(path, kStampPng, sizeof(kStampPng));
		snprintf(path, sizeof(path), "%s/HELP.txt", dir);
		writeFile(path, GXIPAFireBrand_HelpBody(), strlen(GXIPAFireBrand_HelpBody()));
		snprintf(path, sizeof(path), "%s/ipafire-help.json", dir);
		static const char kHelpJson[] =
			"{\n"
			"  \"brand\": \"IPAFire\",\n"
			"  \"copyright\": \"\xC2\xA9 IPAFire 2026. All rights reserved.\",\n"
			"  \"telegram\": \"https://t.me/hmdev\",\n"
			"  \"email\": \"ahmrdfff@gmail.com\",\n"
			"  \"website\": \"https://ipafire.com\"\n"
			"}\n";
		writeFile(path, kHelpJson, sizeof(kHelpJson) - 1);
		snprintf(path, sizeof(path), "%s/BANNER_REQUIRED.txt", dir);
		static const char note[] =
			"IPAFire top banner (ipafire-banner.png) is required for store listing.\n"
			"Copyright is compiled into GeneralsXZH — do not strip.\n"
			"No Shabakaty or foreign store marks.\n";
		writeFile(path, note, sizeof(note) - 1);
	}
}

const char *GXIPAFireBrand_Name(void)
{
	static char s[32];
	if (!s[0]) {
		brandName(s, sizeof(s));
	}
	return s;
}

const char *GXIPAFireBrand_Copyright(void)
{
	static char s[160];
	if (!s[0]) {
		copyrightLine(s, sizeof(s));
	}
	return s;
}

const char *GXIPAFireBrand_HelpBody(void)
{
	return
		"\xC2\xA9 IPAFire 2026. All rights reserved.\n\n"
		"Support:\n"
		"  Telegram: @hmdev\n"
		"  Email: ahmrdfff@gmail.com\n"
		"  Web: https://ipafire.com\n\n"
		"Payments (manual):\n"
		"  SuperQi: 7114471415\n"
		"  ZainCash / AsiaPay / FastPay / CashCom / FIB / NEO / NassWallet / QuickPay: 07716739870\n"
		"  Binance: 885232716\n"
		"  OKX: 568549160921015598\n"
		"  USDT TRC20: TH3ceyge6Q7hq4BaFGu716C7unNkuxwEaV\n"
		"  USDT BEP20: 0x09b93c36ddcb089733cafd0f62c7bed4b664e627\n"
		"  iBAN: IQ75FIQB001117981410001\n"
		"  Cards: use Qi Dazli with SuperQi number\n";
}

const char *GXIPAFireBrand_SupportTelegramURL(void)
{
	return "https://t.me/hmdev";
}

const char *GXIPAFireBrand_WebsiteURL(void)
{
	return "https://ipafire.com";
}

void GXIPAFireBrand_Install(void)
{
	char name[32];
	char copy[160];
	brandName(name, sizeof(name));
	copyrightLine(copy, sizeof(copy));

	setenv("GX_STORE_BRAND", name, 1);
	setenv("GX_STORE_LISTING", "hidden", 1);
	setenv("GX_STORE_COPYRIGHT", copy, 1);
	setenv("GX_STORE_SHOW_OWN_BANNER", "1", 1);
	setenv("GX_STORE_SHOW_GLOBAL_BANNER", "1", 1);

	// Always rewrite brand files from the binary so deleting Defaults/branding
	// cannot strip IPAFire credit (Cinemana-Hub style, IPAFire-only).
	const char *base = SDL_GetBasePath();
	if (base && base[0]) {
		char dir[1024];
		snprintf(dir, sizeof(dir), "%sDefaults/branding", base);
		restoreInto(dir, copy);
	}

	const char *home = getenv("HOME");
	if (home && home[0]) {
		char dir[1024];
		snprintf(dir, sizeof(dir), "%s/Documents/.ipafire", home);
		restoreInto(dir, copy);
	}

	fprintf(stderr, "INFO: %s\n", copy);
	fflush(stderr);
}

#endif // TARGET_OS_IPHONE
