/*
** Hard IPAFire store copyright — compiled into the binary.
** Loose Defaults/branding files are restored from here on every boot so
** deleting them does not remove store credit. No Shabakaty / third-party store marks.
*/
#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

// Writes/restores brand + help files and stamps runtime env. Call once at iOS boot.
void GXIPAFireBrand_Install(void);

// Human-readable copyright for dialogs / logs (always from binary, not disk).
const char *GXIPAFireBrand_Copyright(void);

// Short store mark ("IPAFire").
const char *GXIPAFireBrand_Name(void);

// Multi-line Help body (copyright, support, payments) for in-game MessageBox.
const char *GXIPAFireBrand_HelpBody(void);

// Support Telegram URL.
const char *GXIPAFireBrand_SupportTelegramURL(void);

// Store website URL.
const char *GXIPAFireBrand_WebsiteURL(void);

#endif
