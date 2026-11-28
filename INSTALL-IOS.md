# Install Generals ZH on iPhone / iPad

Unsigned IPA from GitHub Actions. Resign with AltStore / SideStore / TrollStore / Esign.

**Store brand:** IPAFire (NX2Apple-style top banner). Listing on IPAFire is **Hidden**.

## Install

1. Resign and install the IPA.
2. Trust the certificate under **Settings → General → VPN & Device Management**.
3. **Files → On My iPhone/iPad → Generals ZH** — copy your Steam (2732960) `*.big` files (`INIZH.big` + base archives).
4. Open the app — **Setup launcher** (Android-style): Launch Game, Online Account, Language, Graphics, Help.
5. Copy retail data first; Launch Game stays blocked until `INIZH.big` is in Documents.

## Languages

Setup → **Language** has two settings (same as Android/MYSOREZ):

- **Menu / popup language** — Setup dialogs (`menu_language=` in `gx-launcher.ini`)
- **Game text language** — in-game strings (`game_text=` + `Documents/game_language.cfg`)

Packs live under `Defaults/languages/` and copy to `Documents/data/<lang>/`. English uses retail CSF. Restart after changing game text.

## Online

**Sign In / Sign Up** happen in Setup → **Online Account** (Safari device-code, same as Android). That writes `Documents/generalsonline_session.txt`. Then Launch Game → Main Menu → Online joins the lobby. Do not rely on in-game browser login. Full ICE mesh uses GameNetworkingSockets when linked (`SAGE_IOS_GNS`). Mobile↔mobile only — no PC cross-play.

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
