# Phase 2 — iOS launcher (Android Setup parity)

## Done
- `GeneralsMD/Code/Main/iOSLauncher.cpp` — SDL Setup flow:
  - Language EN / AR
  - Game-data gate with import instructions
  - Multiplayer status gate
  - Play
- SwiftUI shell sketch: `ios/Launcher/LauncherRootView.swift` (for signed/xcodegen builds).
- Language prefs persisted in `Documents/gx-launcher.ini`.

## Exit criteria
- Cold start shows Setup; Play only with verified `INIZH.big`.
