# Phase 2 — iOS launcher (Android Setup parity)

## Done
- `GeneralsMD/Code/Main/iOSLauncher.cpp` — SDL Setup (shipping unsigned IPA):
  - Home / Play gated on `INIZH.big`
  - Language EN/AR + more packs
  - Log viewer (`generals-stderr.log`)
  - Graphics / sim-rate / UI scale → `gx-launcher.ini`
  - Online status gate
  - Updates placeholder
- SwiftUI shell: `ios/Launcher/LauncherRootView.swift` (+ README)
- Language/graphics prefs persisted in `Documents/gx-launcher.ini`

## Exit criteria
- Cold start = Setup; Play only with verified archives; EN/AR switchable.
