# Install Generals ZH on iPhone / iPad

Unsigned IPA from GitHub Actions (MYSOREZ-parity port). Resign with AltStore / SideStore / TrollStore / Esign.

## Why it used to "crash" on open

1. **Installed without a proper re-sign** — iOS kills unsigned apps instantly. Deep-sign the app *and* every dylib in `Frameworks/`.
2. **Missing retail `*.big` files** — engine-only IPAs omit `GameData/`. Current builds open a **Setup** flow / **No Game Data** screen instead of crashing.

## Install steps

1. Install the IPA with a resign tool.
2. **Settings → General → VPN & Device Management** → trust the certificate.
3. **Files** → **On My iPhone/iPad** → **Generals ZH**.
4. Copy your retail Zero Hour files (Steam app **2732960** — your own copy):
   - `INIZH.big` plus base Generals `*.big` (Textures, W3D, …)
   - optional: `fonts/`, `dxvk.conf`
5. Launch **Generals ZH** → Setup (language / data / online status) → Play.

Logs: Files → Generals ZH → `generals-stderr.log`.

## Languages (Phase 1 / 4)

- English uses retail CSF inside the archives.
- Arabic and other MYSOREZ packs ship in the IPA under `Defaults/languages/` and copy into `Documents/data/<lang>/generals.str` on first launch.
- Pick language in Setup, or set `language=` in `Documents/gx-launcher.ini`.

## Multiplayer (Phase 3)

GeneralsOnline client sources + iOS glue are in the binary. Live lobby needs GameNetworkingSockets (`scripts/build/ios/build-gns-ios.sh` + `-DSAGE_IOS_GNS=ON`). Policy: mobile↔mobile only (no PC cross-play).

## Artifacts / tags

- CI artifact: `GeneralsZH-iOS-unsigned-<sha>`
- Local copy after download: `artifacts/GeneralsZH-iOS-MYSOREZ-parity.ipa`
- Phase tags: `v-ios-p0` … `v-ios-p4` (same green commit)
- Checklists: `PHASE-0.md` … `PHASE-4.md`

## Check the IPA before install

```text
unzip -l GeneralsZH-iOS.ipa | head
```

Must show `Payload/GeneralsXZH.app/...`  
Must **not** show `Payload/GeneralsXZH.app/GameData/` unless you bundled real `.big` files.
