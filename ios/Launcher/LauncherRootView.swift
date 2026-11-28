import SwiftUI

/// IPAFire store shell — mirrors Android SetupActivity tabs for signed builds.
/// The shipping unsigned IPA uses the native SDL setup launcher in iOSLauncher.cpp
/// (same flows: Launch, Online Account, Language, Graphics, Help).
struct LauncherRootView: View {
    @State private var language = UserDefaults.standard.string(forKey: "gx.language") ?? "english"
    @State private var simRate = UserDefaults.standard.string(forKey: "gx.simRate") ?? "30"
    @State private var status = "Copy retail *.big files into Documents, then Launch Game from Setup."
    @State private var onlineStatus = "Not signed in — use Online Account in the native Setup launcher."

    var body: some View {
        NavigationStack {
            VStack(spacing: 0) {
                ZStack(alignment: .bottomLeading) {
                    if let uiImage = UIImage(named: "IPAFireBanner")
                        ?? UIImage(contentsOfFile: Bundle.main.path(forResource: "ipafire-banner", ofType: "png", inDirectory: "Defaults/branding") ?? "") {
                        Image(uiImage: uiImage)
                            .resizable()
                            .scaledToFill()
                            .frame(maxWidth: .infinity)
                            .frame(height: 120)
                            .clipped()
                    } else {
                        LinearGradient(
                            colors: [Color(red: 0.85, green: 0.12, blue: 0.18), Color(red: 0.15, green: 0.05, blue: 0.08)],
                            startPoint: .leading,
                            endPoint: .trailing
                        )
                        .frame(height: 120)
                    }
                    Text("IPAFire")
                        .font(.system(size: 22, weight: .bold, design: .rounded))
                        .foregroundStyle(.white)
                        .padding(16)
                }
                .frame(maxWidth: .infinity)
                .frame(height: 120)

                Form {
                    Section("Home") {
                        Text(status)
                            .font(.footnote)
                        Text("Sideloaded IPA shows the full Setup menu at boot (Launch / Online / Language / Graphics / Help), matching Android.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                        Button("Save prefs for next launch") {
                            persistPrefs()
                            status = "Saved gx-launcher.ini — relaunch to open native Setup."
                        }
                        .buttonStyle(.borderedProminent)
                    }

                    Section("Language / اللغة") {
                        Picker("Game text", selection: $language) {
                            Text("English").tag("english")
                            Text("العربية").tag("arabic")
                            Text("Português").tag("brazilian")
                            Text("中文").tag("chinese")
                            Text("Français").tag("french")
                            Text("Deutsch").tag("german")
                            Text("Indonesia").tag("indonesian")
                            Text("Interslavic").tag("interslavic")
                            Text("한국어").tag("korean")
                            Text("فارسی").tag("persian")
                            Text("Polski").tag("polish")
                            Text("Русский").tag("russian")
                            Text("Español").tag("spanish")
                            Text("Українська").tag("ukrainian")
                        }
                    }

                    Section("Graphics") {
                        Picker("Sim rate", selection: $simRate) {
                            Text("30 Hz").tag("30")
                            Text("60 Hz").tag("60")
                        }
                        .pickerStyle(.segmented)
                    }

                    Section("Online Account") {
                        Text(onlineStatus)
                            .font(.footnote)
                        Text("Sign In / Sign Up use Safari device-code login (same as Android GeneralsOnlineActivity). Do this in the native Setup launcher before tapping Online in-game.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                        Button("Open playgenerals.online") {
                            if let url = URL(string: "https://www.playgenerals.online/login/") {
                                UIApplication.shared.open(url)
                            }
                        }
                    }

                    Section("Help") {
                        Link("IPAFire site", destination: URL(string: "https://ipafire.com")!)
                        Link("Telegram @hmdev", destination: URL(string: "https://t.me/hmdev")!)
                        Text("© IPAFire 2026. All rights reserved.")
                            .font(.caption2)
                            .foregroundStyle(.secondary)
                    }
                }
            }
            .navigationBarHidden(true)
            .onChange(of: language) { _, _ in persistPrefs() }
            .onChange(of: simRate) { _, _ in persistPrefs() }
            .onAppear { refreshOnlineStatus() }
        }
    }

    private func refreshOnlineStatus() {
        guard let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first else { return }
        let marker = docs.appendingPathComponent("generalsonline_session.txt")
        guard let text = try? String(contentsOf: marker, encoding: .utf8),
              text.contains("session_token=") else {
            onlineStatus = "Not signed in"
            return
        }
        let name = text.split(separator: "\n")
            .first(where: { $0.hasPrefix("display_name=") })
            .map { String($0.dropFirst("display_name=".count)) } ?? "player"
        onlineStatus = "Signed in as \(name)"
    }

    private func persistPrefs() {
        UserDefaults.standard.set(language, forKey: "gx.language")
        UserDefaults.standard.set(simRate, forKey: "gx.simRate")
        if let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first {
            let ini = docs.appendingPathComponent("gx-launcher.ini")
            let body = "language=\(language)\nsim_rate=\(simRate)\n"
            try? body.write(to: ini, atomically: true, encoding: .utf8)
        }
        setenv("GX_LANGUAGE", language, 1)
        setenv("GENERALSX_TEXT_LANGUAGE", language, 1)
        setenv("GX_SIM_RATE", simRate, 1)
        refreshOnlineStatus()
    }
}
