/*
** GeneralsX @feature iOS 28/11/2026
** Launcher-owned GeneralsOnline device-code login (Android parity).
** Uses server-issued LoginCode — local GenerateGamecode is rejected by CheckLogin.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#include "GameNetwork/GeneralsOnline/GeneralsOnline_iOSLauncherAuth.h"

#include <curl/curl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

#include "GameNetwork/GeneralsOnline/json.hpp"

namespace
{
	const char *kApiBase = "https://api.playgenerals.online/env/prod/contract/1/";
	const char *kApiAlt = "https://api-ru.playgenerals.online/env/prod/contract/1/";
	const char *kClientId = "gen_online_30hz";

	struct CurlBuf
	{
		std::string data;
	};

	size_t WriteCb(char *ptr, size_t size, size_t nmemb, void *userdata)
	{
		CurlBuf *b = static_cast<CurlBuf *>(userdata);
		b->data.append(ptr, size * nmemb);
		return size * nmemb;
	}

	std::string DocumentsDir()
	{
		const char *home = getenv("HOME");
		if (!home) {
			return {};
		}
		return std::string(home) + "/Documents";
	}

	std::string SessionPath()
	{
		const std::string docs = DocumentsDir();
		return docs.empty() ? std::string() : docs + "/generalsonline_session.txt";
	}

	std::string DeviceIdPath()
	{
		const std::string docs = DocumentsDir();
		return docs.empty() ? std::string() : docs + "/generalsonline_device.txt";
	}

	std::string ReadKeyFromFile(const std::string &path, const char *key)
	{
		FILE *f = fopen(path.c_str(), "r");
		if (!f) {
			return {};
		}
		char line[4096];
		const size_t keyLen = strlen(key);
		std::string out;
		while (fgets(line, sizeof(line), f)) {
			size_t len = strlen(line);
			while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
				line[--len] = '\0';
			}
			if (strncmp(line, key, keyLen) == 0 && line[keyLen] == '=') {
				out = line + keyLen + 1;
				break;
			}
		}
		fclose(f);
		return out;
	}

	void EnsureDeviceIds(std::string &guid, std::string &mac, std::string &vol)
	{
		guid = ReadKeyFromFile(SessionPath(), "machine_guid");
		mac = ReadKeyFromFile(SessionPath(), "mac_addr");
		vol = ReadKeyFromFile(SessionPath(), "vol_serial");
		if (guid.empty()) {
			guid = ReadKeyFromFile(DeviceIdPath(), "machine_guid");
		}
		if (guid.empty()) {
			char buf[64];
			snprintf(buf, sizeof(buf), "ios-%08x-%08x",
				(unsigned)(SDL_GetTicks() ^ 0xC0FFEEu),
				(unsigned)((uintptr_t)&guid ^ 0xBEEFu));
			guid = buf;
			FILE *f = fopen(DeviceIdPath().c_str(), "w");
			if (f) {
				fprintf(f, "machine_guid=%s\n", guid.c_str());
				fclose(f);
			}
		}
		if (mac.empty()) {
			mac = "00:00:00:00:00:01";
		}
		if (vol.empty()) {
			vol = "ios-vol";
		}
	}

	bool HttpGet(const std::string &url, long &httpStatus, std::string &body)
	{
		body.clear();
		httpStatus = 0;
		CURL *curl = curl_easy_init();
		if (!curl) {
			return false;
		}
		CurlBuf buf;
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCb);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);
		curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
		curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
		curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
		curl_easy_setopt(curl, CURLOPT_USERAGENT, "GeneralsX-iOS-Launcher/1.0");
		const CURLcode rc = curl_easy_perform(curl);
		curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpStatus);
		curl_easy_cleanup(curl);
		if (rc != CURLE_OK) {
			return false;
		}
		body = buf.data;
		return true;
	}

	bool HttpPostJson(const std::string &url, const std::string &jsonBody,
		const char *bearer, long &httpStatus, std::string &body)
	{
		body.clear();
		httpStatus = 0;
		CURL *curl = curl_easy_init();
		if (!curl) {
			return false;
		}
		CurlBuf buf;
		struct curl_slist *headers = nullptr;
		headers = curl_slist_append(headers, "Content-Type: application/json");
		if (bearer && *bearer) {
			char auth[1024];
			snprintf(auth, sizeof(auth), "Authorization: Bearer %s", bearer);
			headers = curl_slist_append(headers, auth);
		}
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonBody.c_str());
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCb);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);
		curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
		curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
		curl_easy_setopt(curl, CURLOPT_USERAGENT, "GeneralsX-iOS-Launcher/1.0");
		const CURLcode rc = curl_easy_perform(curl);
		curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpStatus);
		curl_slist_free_all(headers);
		curl_easy_cleanup(curl);
		if (rc != CURLE_OK) {
			return false;
		}
		body = buf.data;
		return true;
	}

	bool HttpPostJsonWithFallback(const char *endpoint, const std::string &jsonBody,
		const char *bearer, long &httpStatus, std::string &body)
	{
		std::string url = std::string(kApiBase) + endpoint;
		if (HttpPostJson(url, jsonBody, bearer, httpStatus, body) && !body.empty()) {
			return true;
		}
		url = std::string(kApiAlt) + endpoint;
		return HttpPostJson(url, jsonBody, bearer, httpStatus, body);
	}

	std::string FetchLoginCode()
	{
		long status = 0;
		std::string body;
		std::string url = std::string(kApiBase) + "LoginCode";
		if (!HttpGet(url, status, body) || status < 200 || status >= 300 || body.empty()) {
			url = std::string(kApiAlt) + "LoginCode";
			if (!HttpGet(url, status, body) || status < 200 || status >= 300 || body.empty()) {
				fprintf(stderr, "[Online/iOS] LoginCode failed HTTP %ld\n", status);
				return {};
			}
		}
		try {
			nlohmann::json j = nlohmann::json::parse(body);
			if (!j.value("success", false)) {
				return {};
			}
			return j.value("login_code", "");
		} catch (...) {
			return {};
		}
	}

	struct AuthResult
	{
		int state = -1;
		long httpStatus = 0;
		std::string sessionToken;
		std::string refreshToken;
		std::string userId;
		std::string displayName;
		std::string wsUri;
	};

	AuthResult ParseAuth(long httpStatus, const std::string &body)
	{
		AuthResult r;
		r.httpStatus = httpStatus;
		try {
			nlohmann::json j = nlohmann::json::parse(body);
			r.state = j.value("result", -1);
			r.sessionToken = j.value("session_token", "");
			r.refreshToken = j.value("refresh_token", "");
			if (j.contains("user_id")) {
				if (j["user_id"].is_number()) {
					r.userId = std::to_string(j["user_id"].get<int64_t>());
				} else {
					r.userId = j.value("user_id", "");
				}
			}
			r.displayName = j.value("display_name", "");
			r.wsUri = j.value("ws_uri", "");
		} catch (...) {
		}
		return r;
	}

	AuthResult CallCheckLogin(const std::string &code)
	{
		std::string guid, mac, vol;
		EnsureDeviceIds(guid, mac, vol);
		nlohmann::json j;
		j["code"] = code;
		j["client_id"] = kClientId;
		j["machine_guid"] = guid;
		j["mac_addr"] = mac;
		j["vol_serial"] = vol;
		j["exe_crc"] = 0;
		j["ini_crc"] = 0;
		long status = 0;
		std::string body;
		if (!HttpPostJsonWithFallback("CheckLogin", j.dump(), nullptr, status, body)) {
			AuthResult fail;
			fail.httpStatus = status;
			return fail;
		}
		return ParseAuth(status, body);
	}

	AuthResult CallLoginWithToken(const std::string &refreshToken)
	{
		std::string guid, mac, vol;
		EnsureDeviceIds(guid, mac, vol);
		nlohmann::json j;
		j["machine_guid"] = guid;
		j["mac_addr"] = mac;
		j["vol_serial"] = vol;
		j["exe_crc"] = 0;
		j["ini_crc"] = 0;
		long status = 0;
		std::string body;
		if (!HttpPostJsonWithFallback("LoginWithToken", j.dump(), refreshToken.c_str(), status, body)) {
			AuthResult fail;
			fail.httpStatus = status;
			return fail;
		}
		return ParseAuth(status, body);
	}

	bool SaveSession(const AuthResult &r)
	{
		const std::string path = SessionPath();
		if (path.empty() || r.sessionToken.empty() || r.wsUri.empty()) {
			return false;
		}
		std::string guid, mac, vol;
		EnsureDeviceIds(guid, mac, vol);
		FILE *f = fopen(path.c_str(), "w");
		if (!f) {
			return false;
		}
		fprintf(f, "session_token=%s\n", r.sessionToken.c_str());
		fprintf(f, "user_id=%s\n", r.userId.c_str());
		fprintf(f, "display_name=%s\n", r.displayName.c_str());
		fprintf(f, "ws_uri=%s\n", r.wsUri.c_str());
		fprintf(f, "machine_guid=%s\n", guid.c_str());
		fprintf(f, "mac_addr=%s\n", mac.c_str());
		fprintf(f, "vol_serial=%s\n", vol.c_str());
		if (!r.refreshToken.empty()) {
			fprintf(f, "refresh_token=%s\n", r.refreshToken.c_str());
		}
		fclose(f);
		fprintf(stderr, "[Online/iOS] session saved for user=%s\n", r.displayName.c_str());
		return true;
	}

	// UIKit dialogs live in z_generals (iOSNativeDialogs.mm); resolved at final link.
	extern "C" void GX_iOS_Alert(const char *title, const char *message);
	extern "C" int GX_iOS_ActionButtons(const char *title, const char *message,
		const char *const *buttons, int buttonCount, const char *cancelLabel);

	void ShowBox(SDL_Window * /*window*/, const char *title, const char *body)
	{
		SDL_Delay(300);
		GX_iOS_Alert(title, body);
	}

	int ShowButtons(SDL_Window * /*window*/, const char *title, const char *body,
		const char *b0, const char *b1 = nullptr, const char *b2 = nullptr)
	{
		const char *buttons[3];
		int n = 0;
		if (b0) buttons[n++] = b0;
		if (b1) buttons[n++] = b1;
		if (b2) buttons[n++] = b2;
		SDL_Delay(300);
		// Last button is treated as Cancel in older call sites — map Cancel separately.
		if (n >= 2 && b1 && (strcmp(b1, "Cancel") == 0 || (b2 && strcmp(b2, "Cancel") == 0))) {
			const char *positive[2];
			int pn = 0;
			positive[pn++] = b0;
			const char *cancel = "Cancel";
			if (b2 && strcmp(b2, "Cancel") == 0) {
				positive[pn++] = b1;
				cancel = b2;
			} else {
				cancel = b1;
			}
			const int id = GX_iOS_ActionButtons(title, body, positive, pn, cancel);
			if (id < 0) {
				return (b2 && strcmp(b2, "Cancel") == 0) ? 2 : 1;
			}
			return id;
		}
		return GX_iOS_ActionButtons(title, body, buttons, n, "Cancel");
	}
}

extern "C" int GeneralsOnline_iOS_HasSession(void)
{
	const std::string path = SessionPath();
	if (path.empty()) {
		return 0;
	}
	const std::string token = ReadKeyFromFile(path, "session_token");
	const std::string ws = ReadKeyFromFile(path, "ws_uri");
	return (!token.empty() && !ws.empty()) ? 1 : 0;
}

extern "C" const char *GeneralsOnline_iOS_SessionDisplayName(void)
{
	static char name[256];
	name[0] = '\0';
	const std::string n = ReadKeyFromFile(SessionPath(), "display_name");
	if (!n.empty()) {
		snprintf(name, sizeof(name), "%s", n.c_str());
	}
	return name;
}

extern "C" void GeneralsOnline_iOS_SignOut(void)
{
	const std::string path = SessionPath();
	if (!path.empty()) {
		remove(path.c_str());
	}
}

extern "C" int GeneralsOnline_iOS_TryRefreshSession(void)
{
	const std::string refresh = ReadKeyFromFile(SessionPath(), "refresh_token");
	if (refresh.empty()) {
		return GeneralsOnline_iOS_HasSession();
	}
	const AuthResult r = CallLoginWithToken(refresh);
	if (r.state == 1 && !r.sessionToken.empty()) {
		return SaveSession(r) ? 1 : 0;
	}
	return GeneralsOnline_iOS_HasSession();
}

extern "C" int GeneralsOnline_iOS_RunDeviceCodeLogin(SDL_Window *window)
{
	curl_global_init(CURL_GLOBAL_DEFAULT);

	const int choice = ShowButtons(window, "GeneralsOnline",
		"Sign in or create an account on playgenerals.online.\n\n"
		"Safari will open with a device code. Finish Sign In / Sign Up there,\n"
		"then return here and tap Continue.\n\n"
		"© IPAFire 2026",
		"Sign In / Sign Up", "Cancel");
	if (choice != 0) {
		return 0;
	}

	ShowBox(window, "GeneralsOnline", "Requesting login code…");
	const std::string code = FetchLoginCode();
	if (code.empty()) {
		ShowBox(window, "GeneralsOnline",
			"Could not get a login code from the server.\n"
			"Check your network and try again.");
		return 0;
	}

	char url[512];
	snprintf(url, sizeof(url), "https://www.playgenerals.online/login/?gamecode=%s", code.c_str());
	fprintf(stderr, "[Online/iOS] opening Safari %s\n", url);
	SDL_OpenURL(url);

	const int cont = ShowButtons(window, "GeneralsOnline",
		"Finish Sign In or Sign Up in Safari, then tap Continue.\n\n"
		"Create an account on the website if you do not have one.",
		"Continue", "Cancel");
	if (cont != 0) {
		return 0;
	}

	ShowBox(window, "GeneralsOnline", "Checking login…");
	const int maxAttempts = 180;
	for (int i = 0; i < maxAttempts; ++i) {
		AuthResult r = CallCheckLogin(code);
		if (r.httpStatus == 423) {
			ShowBox(window, "GeneralsOnline", "This account is banned.");
			return 0;
		}
		if (r.state == 1 && !r.sessionToken.empty() && !r.wsUri.empty()) {
			if (!SaveSession(r)) {
				ShowBox(window, "GeneralsOnline", "Signed in, but saving the session failed.");
				return 0;
			}
			char msg[512];
			snprintf(msg, sizeof(msg), "Signed in as %s.\n\nYou can Launch Game now.",
				r.displayName.empty() ? "player" : r.displayName.c_str());
			ShowBox(window, "GeneralsOnline", msg);
			return 1;
		}
		// Keep pumping so iOS does not watchdog a fully stuck UI thread.
		SDL_PumpEvents();
		SDL_Delay(1000);
		if (i > 0 && (i % 30) == 0) {
			char waitMsg[256];
			snprintf(waitMsg, sizeof(waitMsg),
				"Still waiting for website confirmation… (%d s)\nTap OK to keep waiting.",
				i);
			const int keep = ShowButtons(window, "GeneralsOnline", waitMsg, "Keep Waiting", "Cancel");
			if (keep != 0) {
				return 0;
			}
		}
	}

	ShowBox(window, "GeneralsOnline",
		"Sign-in timed out.\nComplete login in Safari and try again.");
	return 0;
}

#endif /* TARGET_OS_IPHONE */
