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

GeneralsOnline **FULL** client: Main Menu → Online opens Safari device-code login at playgenerals.online (Sign In / Sign Up on the website), then returns into the game lobby. Full ICE mesh uses GameNetworkingSockets when linked (`SAGE_IOS_GNS`). Mobile↔mobile only — no PC cross-play.

## Intro movies

Copy retail `Data/Movies` (EALogo / Sizzle `.bik` or remuxed `.mp4`) into Documents with your `*.big` files. Missing movies skip gracefully.

## Languages

Credits = IPAFire Help / payments. Get Update = cycle language (english, arabic, brazilian, chinese, french, german, indonesian, interslavic, korean, persian, polish, russian, spanish, ukrainian). Restart after changing language for full text reload.

## Graphics

Options → Detail LOD is live on iOS. Resolution is locked to the device native size.

## Artifacts

- `artifacts/GeneralsZH-iOS.ipa` (or CI `GeneralsZH-iOS-unsigned-<sha>`)
- Branding assets: `Defaults/branding/` (IPAFire banner + COPYRIGHT.txt)
- Hard copyright: compiled into `GeneralsXZH` (`GXIPAFireBrand.cpp`) and Info.plist — restored on every boot; no Shabakaty / foreign store marks

## IPAFire upload (Hidden + top banner)

Dashboard: https://ipafire.com/employees-hub/iapps  

Upload the IPA → set status **Hidden** → set **Iapp Banner Image** (or rely on **Banner for all apps**) → meta `showOwnBanner` / `showGlobalBanner` like other store apps (Cinemana-Hub / NX2Apple pattern).
