import SwiftUI
import UniformTypeIdentifiers

/// MYSOREZ Android Setup parity shell (Phase 2+).
/// Unsigned CI IPA boots the SDL engine which embeds the equivalent flow in
/// `iOSLauncher.cpp`. This SwiftUI surface is the native shell for signed /
/// xcodegen builds and documents the same feature set.
struct LauncherRootView: View {
    @State private var language = UserDefaults.standard.string(forKey: "gx.language") ?? "english"
    @State private var simRate = UserDefaults.standard.string(forKey: "gx.sim_rate") ?? "30"
    @State private var uiScale = UserDefaults.standard.string(forKey: "gx.ui_scale") ?? "1.0"
    @State private var status = "Copy retail *.big files into Documents, then Play."
    @State private var logTail = ""
    @State private var showImporter = false

    private let languages = [
        ("english", "English"),
        ("arabic", "العربية"),
        ("french", "Français"),
        ("german", "Deutsch"),
        ("spanish", "Español"),
        ("russian", "Русский"),
        ("chinese", "中文"),
        ("brazilian", "Português (BR)"),
        ("korean", "한국어"),
        ("polish", "Polski"),
        ("persian", "فارسی"),
        ("indonesian", "Bahasa Indonesia"),
        ("ukrainian", "Українська"),
        ("interslavic", "Interslavic"),
    ]

    var body: some View {
        NavigationStack {
            Form {
                Section("Home") {
                    Text(status)
                        .font(.footnote)
                    Button("Play Zero Hour") {
                        persistPrefs()
                        status = "SDL engine entry launches GameMain after data check (unsigned IPA)."
                    }
                    .buttonStyle(.borderedProminent)
                }

                Section("Language / اللغة") {
                    Picker("Game text", selection: $language) {
                        ForEach(languages, id: \.0) { item in
                            Text(item.1).tag(item.0)
                        }
                    }
                }

                Section("Import game data") {
                    Text("Steam 2732960 retail archives (INIZH.big, Textures.big, W3D.big, …). We do not redistribute EA assets.")
                        .font(.footnote)
                    Button("How to import via Files") {
                        status = "Files → On My iPhone/iPad → Generals ZH — paste *.big from your Steam copy."
                    }
                    Button("Pick folder (signed builds)") {
                        showImporter = true
                    }
                }

                Section("Graphics / Sim") {
                    Picker("Sim rate", selection: $simRate) {
                        Text("30 Hz").tag("30")
                        Text("60 Hz").tag("60")
                    }
                    .pickerStyle(.segmented)
                    Picker("UI scale", selection: $uiScale) {
                        Text("1.0").tag("1.0")
                        Text("1.25").tag("1.25")
                        Text("1.5").tag("1.5")
                    }
                    .pickerStyle(.segmented)
                }

                Section("Multiplayer") {
                    Text("GeneralsOnline client sources ship in the IPA. GameNetworkingSockets for iphoneos is opt-in (SAGE_IOS_GNS). Mobile↔mobile only — no PC cross-play.")
                        .font(.footnote)
                    Button("Online status") {
                        status = "Networking scaffolding present; lobby unlocks when GNS links."
                    }
                }

                Section("Logs") {
                    Button("Refresh log tail") {
                        logTail = Self.readLogTail()
                    }
                    if logTail.isEmpty {
                        Text("No generals-stderr.log yet.")
                            .font(.footnote)
                    } else {
                        Text(logTail)
                            .font(.system(.caption2, design: .monospaced))
                            .textSelection(.enabled)
                    }
                }

                Section("Updates") {
                    Text("Engine OTA placeholder — use GitHub Actions unsigned IPA artifacts for now.")
                        .font(.footnote)
                }
            }
            .navigationTitle("Generals ZH")
            .onChange(of: language) { _, _ in persistPrefs() }
            .onChange(of: simRate) { _, _ in persistPrefs() }
            .onChange(of: uiScale) { _, _ in persistPrefs() }
            .fileImporter(isPresented: $showImporter, allowedContentTypes: [.folder]) { result in
                switch result {
                case .success(let url):
                    status = "Selected \(url.lastPathComponent). Signed builds copy into Documents."
                case .failure(let err):
                    status = "Import cancelled: \(err.localizedDescription)"
                }
            }
        }
    }

    private func persistPrefs() {
        UserDefaults.standard.set(language, forKey: "gx.language")
        UserDefaults.standard.set(simRate, forKey: "gx.sim_rate")
        UserDefaults.standard.set(uiScale, forKey: "gx.ui_scale")
        // Mirror C++ launcher ini when Documents is available.
        if let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first {
            let ini = docs.appendingPathComponent("gx-launcher.ini")
            let body = "language=\(language)\nsim_rate=\(simRate)\nui_scale=\(uiScale)\n"
            try? body.write(to: ini, atomically: true, encoding: .utf8)
        }
        setenv("GX_LANGUAGE", language, 1)
        setenv("GX_SIM_RATE", simRate, 1)
        setenv("GX_UI_SCALE", uiScale, 1)
    }

    private static func readLogTail() -> String {
        guard let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first else {
            return ""
        }
        let url = docs.appendingPathComponent("generals-stderr.log")
        guard let data = try? Data(contentsOf: url), !data.isEmpty else {
            return ""
        }
        let text = String(decoding: data, as: UTF8.self)
        if text.count <= 2000 {
            return text
        }
        return "…\n" + String(text.suffix(2000))
    }
}
