import SwiftUI
import UniformTypeIdentifiers

/// IPAFire store shell (NX2Apple-style top banner). Listing on the store stays Hidden.
/// Unsigned CI IPA boots the SDL engine with a silent start (no Setup dialogs).
struct LauncherRootView: View {
    @State private var language = UserDefaults.standard.string(forKey: "gx.language") ?? "english"
    @State private var status = "Copy retail *.big files into Documents, then Play."

    var body: some View {
        NavigationStack {
            VStack(spacing: 0) {
                // Top banner — same pattern as IPAFire store / NX2Apple hero strip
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
                    Section("Generals ZH") {
                        Text(status)
                            .font(.footnote)
                        Button("Play") {
                            persistPrefs()
                            status = "Engine starts silently when INIZH.big is in Documents."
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

                    Section("Online") {
                        Text("GeneralsOnline client is enabled for iOS (HTTP ready; GNS optional). Mobile↔mobile only.")
                            .font(.footnote)
                    }

                    Section {
                        Text("© IPAFire 2026. All rights reserved.")
                            .font(.caption2)
                            .foregroundStyle(.secondary)
                    }
                }
            }
            .navigationBarHidden(true)
            .onChange(of: language) { _, _ in persistPrefs() }
        }
    }

    private func persistPrefs() {
        UserDefaults.standard.set(language, forKey: "gx.language")
        if let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first {
            let ini = docs.appendingPathComponent("gx-launcher.ini")
            try? "language=\(language)\n".write(to: ini, atomically: true, encoding: .utf8)
        }
        setenv("GX_LANGUAGE", language, 1)
        setenv("GENERALSX_TEXT_LANGUAGE", language, 1)
    }
}
