# iOS Launcher (MYSOREZ Android Setup parity)

## Two surfaces

1. **Unsigned CI IPA (shipping today)** — `GeneralsMD/Code/Main/iOSLauncher.cpp`
   SDL message-box Setup before `GameMain()`:
   - Home / Play (gated on `INIZH.big`)
   - Language (EN/AR + more packs)
   - Logs (`Documents/generals-stderr.log`)
   - Graphics / sim-rate / UI scale → `gx-launcher.ini` + env
   - Online status via `GeneralsOnline_iOS_NetworkingReady()`
   - Updates placeholder (GitHub Actions artifacts)

2. **SwiftUI shell** — `LauncherRootView.swift`
   Same feature checklist for signed / xcodegen builds that host a native UI
   before handing off to the SDL engine binary.

## Import game data

Retail Steam Zero Hour (app `2732960`) `*.big` files only. Copy into the app
Documents folder via the Files app. Empty `GameData/` is never bundled in the
engine-only IPA so Documents mode is used.

## Language packs

Bundled under `Defaults/languages/<lang>/generals.str` and copied on first
launch into `Documents/data/<lang>/`. English uses retail CSF from archives.
