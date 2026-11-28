/*
** GeneralsX @feature iOS 28/11/2026
** Stubs for GeneralsOnline FULL symbols that live in Windows-only lobby UI
** overlays in the GeneralsOnline client tree. Enough for link + Safari
** device-code login / HTTP lobby on iOS.
*/
#include "PreRTS.h"

#include "GameClient/GameText.h"
#include "GameClient/MessageBox.h"
#include "GameNetwork/GameSpyOverlay.h"
#include "GameNetwork/GeneralsOnline/NGMPGame.h"
#include "GameNetwork/GeneralsOnline/NextGenMP_defines.h"

// Defined here; LobbyInterface / Rooms / Social only declare extern.
NGMPGame *TheNGMPGame = nullptr;

// Existing 2-arg buddy toast (WOLBuddyOverlay.cpp).
extern void showNotificationBox(AsciiString nick, UnicodeString message);
extern void updateBuddyInfo(void);

void showNotificationBox(AsciiString nick, UnicodeString message, bool bPlaySound)
{
	(void)bPlaySound;
	showNotificationBox(nick, message);
}

void updateBuddyInfo(bool bIsAutoRefresh, bool bUseCache)
{
	(void)bIsAutoRefresh;
	(void)bUseCache;
	updateBuddyInfo();
}

void OnKickedFromLobby()
{
	if (TheGameText) {
		GSMessageBoxOk(
			TheGameText->fetch("GUI:GSErrorTitle"),
			TheGameText->fetch("GUI:GSKicked"));
	}
}
