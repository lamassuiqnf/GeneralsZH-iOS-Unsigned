// GeneralsX @feature Android port 11/07/2026 This file is NOT ported from
// upstream -- it's our own glue reading the launcher/session marker file and
// kicking off GeneralsOnline login. Extended for iOS 28/11/2026.

#include "GameNetwork/GeneralsOnline/NGMP_interfaces.h"
#include "GameClient/GameText.h"
#include "GameNetwork/GeneralsOnline/GeneralsOnline_AndroidGlue.h"
#include "GameNetwork/GeneralsOnline/OnlineServices_Auth.h"
#include "GameNetwork/GameSpyOverlay.h"
#include "GameClient/MessageBox.h"
#include "GameClient/Shell.h"
#include "Common/GameEngine.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(__ANDROID__) || (defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE)
#include <SDL3/SDL.h>
#endif

#if defined(__ANDROID__) || (defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE)

namespace
{
	struct OnlineSession
	{
		std::string sessionToken;
		std::string userId;
		std::string displayName;
		std::string wsUri;
		std::string machineGuid;
		std::string macAddr;
		std::string volSerial;
		std::string refreshToken;
	};

	std::string SessionDir()
	{
#if defined(__ANDROID__)
		const char *internalPath = SDL_GetAndroidInternalStoragePath();
		return internalPath ? std::string(internalPath) : std::string();
#else
		const char *home = getenv("HOME");
		if (!home) {
			return {};
		}
		return std::string(home) + "/Documents";
#endif
	}

	std::string MarkerPath()
	{
		const std::string dir = SessionDir();
		return dir.empty() ? std::string() : dir + "/generalsonline_session.txt";
	}

	std::string DeviceIdPath()
	{
		const std::string dir = SessionDir();
		return dir.empty() ? std::string() : dir + "/generalsonline_device.txt";
	}

	bool ReadSessionFile(OnlineSession &outSession)
	{
		const std::string path = MarkerPath();
		if (path.empty()) {
			return false;
		}
		FILE *f = fopen(path.c_str(), "r");
		if (!f) {
			fprintf(stderr, "DEBUG-ONLINE: ReadSessionFile bail -- could not open '%s'\n", path.c_str());
			return false;
		}

		char line[2048];
		while (fgets(line, sizeof(line), f) != nullptr) {
			size_t len = strlen(line);
			while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
				line[--len] = '\0';
			}
			char *eq = strchr(line, '=');
			if (!eq) {
				continue;
			}
			*eq = '\0';
			const char *key = line;
			const char *value = eq + 1;
			if (strcmp(key, "session_token") == 0) outSession.sessionToken = value;
			else if (strcmp(key, "user_id") == 0) outSession.userId = value;
			else if (strcmp(key, "display_name") == 0) outSession.displayName = value;
			else if (strcmp(key, "ws_uri") == 0) outSession.wsUri = value;
			else if (strcmp(key, "machine_guid") == 0) outSession.machineGuid = value;
			else if (strcmp(key, "mac_addr") == 0) outSession.macAddr = value;
			else if (strcmp(key, "vol_serial") == 0) outSession.volSerial = value;
			else if (strcmp(key, "refresh_token") == 0) outSession.refreshToken = value;
		}
		fclose(f);

		const bool bValid = !outSession.sessionToken.empty() && !outSession.wsUri.empty();
		fprintf(stderr, "DEBUG-ONLINE: ReadSessionFile '%s' hasToken=%d hasWs=%d valid=%d\n",
			path.c_str(), !outSession.sessionToken.empty(), !outSession.wsUri.empty(), (int)bValid);
		return bValid;
	}

	void EnsureDeviceIdentity(OnlineSession &session)
	{
		if (!session.machineGuid.empty()) {
			return;
		}
		const std::string path = DeviceIdPath();
		if (!path.empty()) {
			FILE *f = fopen(path.c_str(), "r");
			if (f) {
				char buf[128] = {0};
				if (fgets(buf, sizeof(buf), f)) {
					size_t len = strlen(buf);
					while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
						buf[--len] = '\0';
					}
					if (len > 0) {
						session.machineGuid = buf;
					}
				}
				fclose(f);
			}
		}
		if (session.machineGuid.empty()) {
			char generated[64];
			snprintf(generated, sizeof(generated), "ios-%08x-%08x",
				(unsigned)(SDL_GetTicks() ^ 0xA5A5u),
				(unsigned)((uintptr_t)&session ^ 0x5A5Au));
			session.machineGuid = generated;
			if (!path.empty()) {
				FILE *out = fopen(path.c_str(), "w");
				if (out) {
					fprintf(out, "%s\n", session.machineGuid.c_str());
					fclose(out);
				}
			}
		}
		if (session.macAddr.empty()) {
			session.macAddr = "00:00:00:00:00:01";
		}
		if (session.volSerial.empty()) {
			session.volSerial = "ios-vol";
		}
	}

#if defined(__ANDROID__)
	bool ReadRefreshTokenFromLauncherPrefs(std::string &out)
	{
		const char *internalPath = SDL_GetAndroidInternalStoragePath();
		if (!internalPath) {
			return false;
		}
		std::string path = std::string(internalPath) + "/../shared_prefs/generalsonline_session.xml";
		FILE *f = fopen(path.c_str(), "r");
		if (!f) {
			return false;
		}
		std::string xml;
		char buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
			xml.append(buf, n);
		}
		fclose(f);
		const std::string key = "<string name=\"refresh_token\">";
		size_t start = xml.find(key);
		if (start == std::string::npos) {
			return false;
		}
		start += key.size();
		size_t end = xml.find("</string>", start);
		if (end == std::string::npos || end == start) {
			return false;
		}
		out = xml.substr(start, end - start);
		return true;
	}
#endif
}

void AbortGeneralsOnlineStart(bool authRejected, const char *curlError)
{
	ClearGSMessageBoxes();
	if (NGMP_OnlineServicesManager::GetInstance() != nullptr) {
		NGMP_OnlineServicesManager::GetInstance()->SetPendingFullTeardown(
			EGOTearDownReason::USER_REQUESTED_SILENT);
	}
	UnicodeString body = authRejected
		? TheGameText->fetchOrSubstitute("GX:OnlineNeedsSignIn",
			L"Online sign-in expired or was refused. Sign in again, then retry Online.")
		: TheGameText->fetchOrSubstitute("GX:OnlineNeedsSignIn",
			L"Could not connect to GeneralsOnline. Check your network and try again.");
	(void)curlError;
	MessageBoxOk(TheGameText->fetch("GUI:CannotConnectToServservTitle"), body, nullptr);
}

void GeneralsOnline_GetDeviceIdentity(std::string &outMachineGuid,
	std::string &outMacAddr, std::string &outVolSerial)
{
	outMachineGuid.clear();
	outMacAddr.clear();
	outVolSerial.clear();

	static bool s_read = false;
	static std::string s_machineGuid;
	static std::string s_macAddr;
	static std::string s_volSerial;

	if (!s_read) {
		OnlineSession session;
		ReadSessionFile(session);
		EnsureDeviceIdentity(session);
		s_machineGuid = session.machineGuid;
		s_macAddr = session.macAddr;
		s_volSerial = session.volSerial;
		s_read = true;
	}

	outMachineGuid = s_machineGuid;
	outMacAddr = s_macAddr;
	outVolSerial = s_volSerial;
}

bool GeneralsOnline_ReadStoredRefreshToken(std::string &outRefreshToken)
{
	outRefreshToken.clear();
	OnlineSession session;
	ReadSessionFile(session);
	if (!session.refreshToken.empty()) {
		outRefreshToken = session.refreshToken;
		return true;
	}
#if defined(__ANDROID__)
	return ReadRefreshTokenFromLauncherPrefs(outRefreshToken);
#else
	return false;
#endif
}

bool GeneralsOnline_StoreRenewedSession(const std::string &sessionToken, const std::string &refreshToken)
{
	std::string path = MarkerPath();
	if (path.empty()) {
		return false;
	}
	std::string content;
	FILE *in = fopen(path.c_str(), "r");
	if (in) {
		char line[4096];
		while (fgets(line, sizeof(line), in) != nullptr) {
			if (strncmp(line, "session_token=", 14) == 0 || strncmp(line, "refresh_token=", 14) == 0) {
				continue;
			}
			content += line;
			if (!content.empty() && content.back() != '\n') {
				content += '\n';
			}
		}
		fclose(in);
	}
	content = "session_token=" + sessionToken + "\n" + content;
	if (!refreshToken.empty()) {
		content += "refresh_token=" + refreshToken + "\n";
	}

	std::string tmp = path + ".tmp";
	FILE *out = fopen(tmp.c_str(), "w");
	if (!out) {
		return false;
	}
	bool bOk = fwrite(content.data(), 1, content.size(), out) == content.size();
	bOk = (fclose(out) == 0) && bOk;
	if (!bOk || rename(tmp.c_str(), path.c_str()) != 0) {
		remove(tmp.c_str());
		return false;
	}
	return true;
}

static bool ConnectWithSession(const OnlineSession &session)
{
	if (NGMP_OnlineServicesManager::GetInstance() == nullptr) {
		NGMP_OnlineServicesManager::CreateInstance();
		NGMP_OnlineServicesManager::GetInstance()->Init();
	}

	NGMP_OnlineServices_AuthInterface *pAuthInterface =
		NGMP_OnlineServicesManager::GetInterface<NGMP_OnlineServices_AuthInterface>();
	if (pAuthInterface != nullptr) {
		int64_t userID = static_cast<int64_t>(std::strtoll(session.userId.c_str(), nullptr, 10));
		pAuthInterface->SetExternalSession(session.sessionToken, userID, session.displayName);
		pAuthInterface->GoToDetermineNetworkCaps();
	}

	ClearGSMessageBoxes();
	GSMessageBoxNoButtons(UnicodeString(L"GeneralsOnline"), TheGameText->fetch("GX:Connecting"), false);

	const std::string wsUri = session.wsUri;
	auto connect = [wsUri]() {
		NGMP_OnlineServicesManager::GetInstance()->OnLogin(ELoginResult::Success, wsUri.c_str(), []() {
			ClearGSMessageBoxes();
			TheShell->push("Menus/WOLWelcomeMenu.wnd");
		});
	};

	if (pAuthInterface != nullptr && pAuthInterface->SessionTokenExpiresWithin(60)) {
		pAuthInterface->RefreshToken([connect, pAuthInterface](bool bRenewed) {
			if (!bRenewed && pAuthInterface->SessionTokenExpiresWithin(0)) {
				AbortGeneralsOnlineStart(true, nullptr);
				return;
			}
			connect();
		});
	} else {
		connect();
	}
	return true;
}

bool TryStartGeneralsOnline()
{
	fprintf(stderr, "DEBUG-ONLINE: TryStartGeneralsOnline enter\n");
	OnlineSession session;
	if (ReadSessionFile(session)) {
		EnsureDeviceIdentity(session);
		fprintf(stderr, "DEBUG-ONLINE: session found, userId=%s\n", session.userId.c_str());
		return ConnectWithSession(session);
	}

	// No saved session: start GeneralsOnline device-code login in the browser
	// (same end state as the Android launcher sign-in).
	fprintf(stderr, "DEBUG-ONLINE: no session — starting BeginLogin device-code flow\n");
	if (NGMP_OnlineServicesManager::GetInstance() == nullptr) {
		NGMP_OnlineServicesManager::CreateInstance();
		NGMP_OnlineServicesManager::GetInstance()->Init();
	}
	NGMP_OnlineServices_AuthInterface *pAuthInterface =
		NGMP_OnlineServicesManager::GetInterface<NGMP_OnlineServices_AuthInterface>();
	if (pAuthInterface == nullptr) {
		return false;
	}
	EnsureDeviceIdentity(session);
	pAuthInterface->BeginLogin();
	return true;
}

#else // neither Android nor iOS

void AbortGeneralsOnlineStart(bool, const char *)
{
}

void GeneralsOnline_GetDeviceIdentity(std::string &outMachineGuid,
	std::string &outMacAddr, std::string &outVolSerial)
{
	outMachineGuid.clear();
	outMacAddr.clear();
	outVolSerial.clear();
}

bool GeneralsOnline_ReadStoredRefreshToken(std::string &outRefreshToken)
{
	outRefreshToken.clear();
	return false;
}

bool GeneralsOnline_StoreRenewedSession(const std::string &, const std::string &)
{
	return false;
}

bool TryStartGeneralsOnline()
{
	return false;
}

#endif
