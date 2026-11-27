# Phase 3 — GeneralsOnline on iOS

## Done
- Full MYSOREZ GeneralsOnline sources + headers under `GeneralsMD/Code/GameEngine/.../GeneralsOnline/`.
- `GeneralsOnline_iOSGlue.cpp` (`NetworkingReady`, HTTP reachable, STUN hint, status summary).
- `cmake/generals_online_ios.cmake` — glue into `z_generals`; `SAGE_IOS_GNS` opt-in for GameNetworkingSockets.
- Launcher Online screen + Info.plist local-network usage string.
- Policy documented: **no PC cross-play**.

## Remaining for live lobby play
- Cross-build GameNetworkingSockets for `iphoneos` arm64 into `deps/ios/GameNetworkingSockets`.
- Compile full GeneralsOnline `.cpp` set (HTTP/curl + NextGenTransport) with iOS.
- Wire ICE/STUN/TURN and lobby sign-in end-to-end.

## Exit criteria (this milestone)
- Sources + glue ship in IPA; launcher reports Online scaffolding; offline play works.
- Live iOS↔iOS matchmaking requires GNS prebuild (`SAGE_IOS_GNS=ON`).
