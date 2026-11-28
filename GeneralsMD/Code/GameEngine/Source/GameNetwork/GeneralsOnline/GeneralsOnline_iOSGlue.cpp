/*
** iOS glue for GeneralsOnline.
** Provides TryStartGeneralsOnline for MainMenuUtils so Online does not hit
** dead EA GameSpy DNS. Full lobby client is behind SAGE_IOS_GENERALS_ONLINE_FULL.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include <cstdio>
#include <cstdlib>
#include <SDL3/SDL.h>

#if defined(SAGE_IOS_GNS) && SAGE_IOS_GNS
#define GX_IOS_GNS_LINKED 1
#else
#define GX_IOS_GNS_LINKED 0
#endif

// Used by MainMenuUtils Online dialog (OK → open Sign In / Sign Up page).
void GeneralsOnline_OpenSignInURL(void)
{
	SDL_OpenURL("https://www.playgenerals.online/login/");
}

#if defined(SAGE_IOS_GENERALS_ONLINE_FULL) && SAGE_IOS_GENERALS_ONLINE_FULL
// Full client provides the real TryStartGeneralsOnline in GeneralsOnline_AndroidGlue.cpp.
#else

// Lightweight stub: MainMenuUtils shows the GeneralsOnline sign-in guidance
// instead of "unable to fetch a connection with … Zero Hour servers".
bool TryStartGeneralsOnline()
{
	fprintf(stderr, "[Online/iOS] TryStartGeneralsOnline: full client not linked yet\n");
	return false;
}

#endif

extern "C" void GeneralsOnline_iOS_Log(const char *msg)
{
	if (msg) {
		fprintf(stderr, "[Online/iOS] %s\n", msg);
	}
}

extern "C" int GeneralsOnline_iOS_NetworkingReady(void)
{
	return 1;
}

extern "C" int GeneralsOnline_iOS_HttpReachable(void)
{
	return 1;
}

extern "C" int GeneralsOnline_iOS_GnsLinked(void)
{
	return GX_IOS_GNS_LINKED;
}

extern "C" const char *GeneralsOnline_iOS_StatusSummary(void)
{
	static char buf[256];
	snprintf(buf, sizeof(buf),
		"Online iOS: HTTP ready; GNS=%s; fullClient=%s; mobile-only (no PC cross-play)",
		GX_IOS_GNS_LINKED ? "linked" : "pending",
#if defined(SAGE_IOS_GENERALS_ONLINE_FULL) && SAGE_IOS_GENERALS_ONLINE_FULL
		"on"
#else
		"off"
#endif
	);
	return buf;
}

extern "C" void GeneralsOnline_iOS_ApplyStunTurnHints(void)
{
	if (!getenv("GX_GNS_STUN")) {
		setenv("GX_GNS_STUN", "stun:stun.l.google.com:19302", 0);
	}
	if (!getenv("GX_ONLINE_PLATFORM")) {
		setenv("GX_ONLINE_PLATFORM", "ios", 0);
	}
	GeneralsOnline_iOS_Log(GeneralsOnline_iOS_StatusSummary());
}

#endif // TARGET_OS_IPHONE
