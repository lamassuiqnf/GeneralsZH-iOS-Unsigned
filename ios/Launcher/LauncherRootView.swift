import SwiftUI

/// MYSOREZ Android Setup parity shell (Phase 2).
/// The unsigned CI IPA currently boots the SDL engine binary which embeds an
/// equivalent launcher flow in C++ (`iOSLauncher.cpp`). This SwiftUI surface
/// is the native shell target for signed / xcodegen builds.
struct LauncherRootView: View {
    @State private var language = "english"
    @State private var status = "Copy retail *.big files into Documents, then Play."

    var body: some View {
        NavigationStack {
            Form {
                Section("Language / اللغة") {
                    Picker("Game text", selection: $language) {
                        Text("English").tag("english")
                        Text("العربية").tag("arabic")
                    }
                    .pickerStyle(.segmented)
                }
                Section("Game data") {
                    Text(status)
                        .font(.footnote)
                    Button("How to import") {
                        status = "Files → On My iPhone → Generals ZH — paste INIZH.big and other archives from Steam 2732960."
                    }
                }
                Section("Multiplayer") {
                    Text("GeneralsOnline: engine sources bundled; iOS GNS networking in Phase 3.")
                        .font(.footnote)
                }
                Section {
                    Button("Play Zero Hour") {
                        status = "Launch is handled by the SDL engine entry in the unsigned IPA build."
                    }
                    .buttonStyle(.borderedProminent)
                }
            }
            .navigationTitle("Generals ZH")
        }
    }
}
