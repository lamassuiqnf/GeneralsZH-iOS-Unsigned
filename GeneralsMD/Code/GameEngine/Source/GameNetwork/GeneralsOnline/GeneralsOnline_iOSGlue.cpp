/*
** iOS glue for GeneralsOnline (Phase 3 scaffolding).
** Android has GeneralsOnline_AndroidGlue.cpp; iOS uses this stub until
** GameNetworkingSockets is linked for iphoneos.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include <cstdio>

extern "C" void GeneralsOnline_iOS_Log(const char *msg)
{
	if (msg) {
		fprintf(stderr, "[GeneralsOnline/iOS] %s\n", msg);
	}
}

extern "C" int GeneralsOnline_iOS_NetworkingReady(void)
{
	// 0 until GameNetworkingSockets is built and NextGenTransport is wired.
	return 0;
}

#endif
