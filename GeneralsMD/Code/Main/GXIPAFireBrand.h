/*
** Hard IPAFire store copyright — compiled into the binary (NX2Apple-style).
** Loose Defaults/branding files are restored from here on every boot so
** deleting them does not remove store credit. No Shabakaty / third-party store marks.
*/
#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

// Writes/restores brand files + stamps runtime env. Call once at iOS boot.
void GXIPAFireBrand_Install(void);

// Human-readable copyright for dialogs / logs (always from binary, not disk).
const char *GXIPAFireBrand_Copyright(void);

// Short store mark ("IPAFire").
const char *GXIPAFireBrand_Name(void);

#endif
