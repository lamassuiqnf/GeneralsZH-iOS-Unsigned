/*
** GeneralsX — logging gate used by GeneralsOnline helpers.
** On iOS/desktop there is no launcher "Collect logs" switch; logging stays on.
*/
#pragma once

inline bool GXLoggingDisabled()
{
	return false;
}
