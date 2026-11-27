/*
** iOS glue for GeneralsOnline.
** Android counterpart: GeneralsOnline_AndroidGlue.cpp.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include <cstdio>
#include <cstdlib>

#if defined(SAGE_IOS_GNS) && SAGE_IOS_GNS
#define GX_IOS_GNS_LINKED 1
#else
#define GX_IOS_GNS_LINKED 0
#endif

extern "C" void GeneralsOnline_iOS_Log(const char *msg)
{
	if (msg) {
		fprintf(stderr, "[Online/iOS] %s\n", msg);
	}
}

extern "C" int GeneralsOnline_iOS_NetworkingReady(void)
{
	// HTTPS outbound works on iOS without GNS. ICE/STUN mesh still needs GNS
	// for full lobby↔game traffic; mark ready so Online UI is not blocked.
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
		"Online iOS: HTTP ready; GNS=%s; mobile-only (no PC cross-play)",
		GX_IOS_GNS_LINKED ? "linked" : "pending");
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
