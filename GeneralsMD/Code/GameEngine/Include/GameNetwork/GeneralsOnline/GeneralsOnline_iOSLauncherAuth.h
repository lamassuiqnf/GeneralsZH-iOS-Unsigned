/*
** GeneralsX @feature iOS 28/11/2026
** Pre-game GeneralsOnline auth owned by the iOS setup launcher
** (same role as Android GeneralsOnlineActivity / GeneralsOnlineSession).
*/
#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/** True if Documents/generalsonline_session.txt has a usable session. */
int GeneralsOnline_iOS_HasSession(void);

/** Display name from the session file, or empty string. */
const char *GeneralsOnline_iOS_SessionDisplayName(void);

/** Clear local session marker (sign out). */
void GeneralsOnline_iOS_SignOut(void);

/**
 * Android-style device-code login:
 * GET LoginCode → open Safari → after user finishes, poll CheckLogin →
 * write generalsonline_session.txt.
 * Returns 1 on success.
 */
int GeneralsOnline_iOS_RunDeviceCodeLogin(SDL_Window *window);

/** Trade refresh_token for a fresh session (launch-time, like Android). */
int GeneralsOnline_iOS_TryRefreshSession(void);

#ifdef __cplusplus
}
#endif

#endif /* TARGET_OS_IPHONE */
