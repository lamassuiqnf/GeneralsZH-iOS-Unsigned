# Phase 3 — GeneralsOnline on iOS

## Done
- Full MYSOREZ GeneralsOnline sources + headers under `GeneralsMD/Code/GameEngine/.../GeneralsOnline/`.
- `GeneralsOnline_iOSGlue.cpp` (`NetworkingReady`, HTTP reachable, STUN hint, status summary).
- `cmake/generals_online_ios.cmake` — glue into `z_generals`; `SAGE_IOS_GNS` opt-in for GameNetworkingSockets.
- Launcher Online screen + Info.plist local-network usage string.
- Policy documented: **no PC cross-play**.

## Done (follow-up)
- Compile GeneralsOnline HTTP/auth/lobby sources into iOS `z_gameengine`.
- MainMenu Online → GeneralsOnline (skip dead EA GameSpy DNS).
- Device-code login via Safari (`SDL_OpenURL`) + Documents session file.

## Remaining for live matches
- Cross-build GameNetworkingSockets for `iphoneos` arm64 (`SAGE_IOS_GNS=ON`).
- Wire ICE/STUN/TURN end-to-end for iOS↔iOS games.

## Exit criteria
- Online button reaches GeneralsOnline sign-in / lobby over HTTP+WS.
- Live matches require GNS prebuild.
