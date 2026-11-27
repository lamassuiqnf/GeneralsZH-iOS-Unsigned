# Phase 3 — GeneralsOnline on iOS

## Done
- Imported MYSOREZ GeneralsOnline sources + headers under `GeneralsMD/Code/GameEngine/.../GeneralsOnline/`.
- `GeneralsOnline_iOSGlue.cpp` stub (`GeneralsOnline_iOS_NetworkingReady` → 0).
- `cmake/generals_online_ios.cmake` wires glue into `z_generals`; `SAGE_IOS_GNS` opt-in for GameNetworkingSockets.

## Remaining for full online play
- Cross-build GameNetworkingSockets for iphoneos arm64.
- Compile full GeneralsOnline `.cpp` set with iOS HTTP stack (replace Android-only glue).
- Launcher sign-in / online-data screens (extend `iOSLauncher.cpp` / SwiftUI).
- Respect GeneralsOnline no-PC-cross-play policy.

## Exit criteria (this milestone)
- Sources + glue ship in IPA tree; launcher reports Online scaffolding; offline play works.
