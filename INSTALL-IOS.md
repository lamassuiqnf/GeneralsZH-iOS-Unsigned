# Install Generals ZH on iPhone / iPad

Unsigned IPA from GitHub Actions. Resign with AltStore / SideStore / TrollStore / Esign.

**Store brand:** IPAFire (NX2Apple-style top banner). Listing on IPAFire is **Hidden**.

## Install

1. Resign and install the IPA.
2. Trust the certificate under **Settings → General → VPN & Device Management**.
3. **Files → On My iPhone/iPad → Generals ZH** — copy your Steam (2732960) `*.big` files (`INIZH.big` + base archives).
4. Open the app — **no Setup dialogs**; it boots straight in when data is present.

If archives are missing you get a single **No Game Data** notice, then exit.

## Languages

Arabic and other packs are in `Defaults/languages/` and copy to `Documents/data/<lang>/`. English uses retail CSF. Set `language=` in `gx-launcher.ini` to override.

## Online

GeneralsOnline is enabled for iOS (HTTP ready). Full ICE mesh uses GameNetworkingSockets when linked (`SAGE_IOS_GNS`). Mobile↔mobile only — no PC cross-play.

## Artifacts

- `artifacts/GeneralsZH-iOS.ipa` (or CI `GeneralsZH-iOS-unsigned-<sha>`)
- Branding assets: `Defaults/branding/` (IPAFire banner + COPYRIGHT.txt)
- Hard copyright: compiled into `GeneralsXZH` (`GXIPAFireBrand.cpp`) and Info.plist — restored on every boot; no Shabakaty / foreign store marks

## IPAFire upload (Hidden + top banner)

Dashboard: https://ipafire.com/employees-hub/iapps  

Upload the IPA → set status **Hidden** → set **Iapp Banner Image** (or rely on **Banner for all apps**) → meta `showOwnBanner` / `showGlobalBanner` like other store apps (Cinemana-Hub / NX2Apple pattern).
