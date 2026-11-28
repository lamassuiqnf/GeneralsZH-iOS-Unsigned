import SwiftUI

/// IPAFire store shell — Android/MYSOREZ Setup parity for signed builds.
/// Shipping unsigned IPA uses native SDL Setup in iOSLauncher.cpp.
struct LauncherRootView: View {
    @State private var menuLanguage = UserDefaults.standard.string(forKey: "gx.menuLanguage") ?? "english"
    @State private var gameText = UserDefaults.standard.string(forKey: "gx.gameText") ?? "english"
    @State private var simRate = UserDefaults.standard.string(forKey: "gx.simRate") ?? "30"
    @State private var status = "Native Setup opens at boot: Launch / Online / Language / Graphics / Help."
    @State private var onlineStatus = "Not signed in"

    private let languages: [(String, String)] = [
        ("english", "English"),
        ("arabic", "Arabic"),
        ("brazilian", "Portuguese (BR)"),
        ("chinese", "Chinese"),
        ("french", "French"),
        ("german", "German"),
        ("indonesian", "Indonesian"),
        ("interslavic", "Interslavic"),
        ("korean", "Korean"),
        ("persian", "Persian"),
        ("polish", "Polish"),
        ("russian", "Russian"),
        ("spanish", "Spanish"),
        ("ukrainian", "Ukrainian"),
    ]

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
                        Button("Save prefs for next launch") {
                            persistPrefs()
                            status = "Saved gx-launcher.ini + game_language.cfg"
                        }
                        .buttonStyle(.borderedProminent)
                    }

                    Section("Menu / popup language") {
                        Text("Setup dialogs and launcher UI (Android language_tag).")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                        Picker("Menu language", selection: $menuLanguage) {
                            ForEach(languages, id: \.0) { item in
                                Text(item.1).tag(item.0)
                            }
                        }
                    }

                    Section("Game text language") {
                        Text("In-game string tables (Android game_text_token). Restart after change.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                        Picker("Game text", selection: $gameText) {
                            ForEach(languages, id: \.0) { item in
                                Text(item.1).tag(item.0)
                            }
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
                        Text("Sign In / Sign Up in the native Setup launcher (Safari device-code).")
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
                        Text("IPAFire 2026. All rights reserved.")
                            .font(.caption2)
                            .foregroundStyle(.secondary)
                    }
                }
            }
            .navigationBarHidden(true)
            .onChange(of: menuLanguage) { _, _ in persistPrefs() }
            .onChange(of: gameText) { _, _ in persistPrefs() }
            .onChange(of: simRate) { _, _ in persistPrefs() }
            .onAppear {
                refreshOnlineStatus()
                loadFromIni()
            }
        }
    }

    private func loadFromIni() {
        guard let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first else { return }
        if let text = try? String(contentsOf: docs.appendingPathComponent("gx-launcher.ini"), encoding: .utf8) {
            for line in text.split(separator: "\n") {
                if line.hasPrefix("menu_language=") {
                    menuLanguage = String(line.dropFirst("menu_language=".count))
                } else if line.hasPrefix("game_text=") {
                    gameText = String(line.dropFirst("game_text=".count))
                } else if line.hasPrefix("sim_rate=") {
                    simRate = String(line.dropFirst("sim_rate=".count))
                } else if line.hasPrefix("language="), menuLanguage == "english" {
                    // migrate old single key
                    menuLanguage = String(line.dropFirst("language=".count))
                }
            }
        }
        if let cfg = try? String(contentsOf: docs.appendingPathComponent("game_language.cfg"), encoding: .utf8) {
            let token = cfg.trimmingCharacters(in: .whitespacesAndNewlines)
            if !token.isEmpty { gameText = token }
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
        UserDefaults.standard.set(menuLanguage, forKey: "gx.menuLanguage")
        UserDefaults.standard.set(gameText, forKey: "gx.gameText")
        UserDefaults.standard.set(simRate, forKey: "gx.simRate")
        if let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first {
            let ini = docs.appendingPathComponent("gx-launcher.ini")
            let body = """
            menu_language=\(menuLanguage)
            language=\(menuLanguage)
            game_text=\(gameText)
            sim_rate=\(simRate)

            """
            try? body.write(to: ini, atomically: true, encoding: .utf8)
            try? "\(gameText)\n".write(to: docs.appendingPathComponent("game_language.cfg"), atomically: true, encoding: .utf8)
        }
        setenv("GX_MENU_LANGUAGE", menuLanguage, 1)
        setenv("GX_LANGUAGE", menuLanguage, 1)
        setenv("GENERALSX_TEXT_LANGUAGE", gameText, 1)
        setenv("CNC_ZH_LANGUAGE", gameText, 1)
        setenv("GX_SIM_RATE", simRate, 1)
        refreshOnlineStatus()
    }
}
