/*
** iOS glue for GeneralsOnline (Phase 3).
** Android counterpart: GeneralsOnline_AndroidGlue.cpp.
** Full NextGenTransport needs GameNetworkingSockets (SAGE_IOS_GNS=ON).
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#if defined(SAGE_IOS_GNS) && SAGE_IOS_GNS
#define GX_IOS_GNS_LINKED 1
#else
#define GX_IOS_GNS_LINKED 0
#endif

extern "C" void GeneralsOnline_iOS_Log(const char *msg)
{
	if (msg) {
		fprintf(stderr, "[GeneralsOnline/iOS] %s\n", msg);
	}
}

extern "C" int GeneralsOnline_iOS_NetworkingReady(void)
{
	return GX_IOS_GNS_LINKED ? 1 : 0;
}

extern "C" int GeneralsOnline_iOS_HttpReachable(void)
{
	// HTTPS outbound is allowed via Info.plist ATS defaults; ICE/STUN needs GNS.
	return 1;
}

extern "C" const char *GeneralsOnline_iOS_StatusSummary(void)
{
	static char buf[256];
	snprintf(buf, sizeof(buf),
		"GeneralsOnline iOS: sources present; GNS=%s; HTTP outbound OK; no PC cross-play",
		GX_IOS_GNS_LINKED ? "linked" : "off");
	return buf;
}

extern "C" void GeneralsOnline_iOS_ApplyStunTurnHints(void)
{
	// Mirror Android ICE defaults via env until NextGenTransport compiles.
	if (!getenv("GX_GNS_STUN")) {
		setenv("GX_GNS_STUN", "stun:stun.l.google.com:19302", 0);
	}
	GeneralsOnline_iOS_Log(GeneralsOnline_iOS_StatusSummary());
}

#endif // TARGET_OS_IPHONE
