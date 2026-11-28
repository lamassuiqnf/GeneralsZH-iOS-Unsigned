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

NGMPGame *TheNGMPGame = nullptr;

void showNotificationBox(AsciiString nick, UnicodeString message, bool bPlaySound)
{
	(void)bPlaySound;
	UnicodeString body = message;
	if (nick.isNotEmpty() && TheGameText) {
		// Keep body as-passed; nick is already baked into many callers' strings.
		(void)nick;
	}
	if (TheGameText) {
		MessageBoxOk(TheGameText->fetch("GUI:Message"), body, nullptr);
	}
}

void updateBuddyInfo(bool bIsAutoRefresh, bool bUseCache)
{
	(void)bIsAutoRefresh;
	(void)bUseCache;
	// Buddy overlay refresh is optional on iOS; no-op keeps lobby HTTP usable.
}

void OnKickedFromLobby()
{
	if (TheGameText) {
		GSMessageBoxOk(
			TheGameText->fetch("GUI:GSErrorTitle"),
			TheGameText->fetch("GUI:GSKicked"));
	}
}
