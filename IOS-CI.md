# iOS unsigned IPA — GitHub Actions

This repo builds **Command & Conquer: Generals Zero Hour** for iPhone/iPad on GitHub-hosted `macos-14` runners and uploads an **unsigned** `.ipa` artifact.

## Trigger the build

1. Push to `main`, or
2. GitHub → **Actions** → **Build Generals Zero Hour — iOS** → **Run workflow**
   - Leave `skip_assets` = `true` (recommended). Game data is copyrighted and is not in this repo.

## Download the IPA

After the run finishes (~15–30+ min cold, faster with cache):

1. Open the completed workflow run
2. Download artifact `GeneralsZH-iOS-unsigned-<sha>`
3. Inside: `GeneralsZH-iOS.ipa`

A valid IPA must unzip to `Payload/GeneralsXZH.app/` with a real `CFBundleIdentifier`
(e.g. `com.cnc.generalszh`). Older broken builds zipped the `.app` at the zip root and
had an empty bundle id — those are not installable.

## Install on a device

An unsigned IPA will not install from the App Store or a normal double-tap. You must resign it for your Apple ID, for example with:

- [AltStore](https://altstore.io/) / SideStore
- [TrollStore](https://github.com/opa334/TrollStore) (compatible devices)
- Xcode / `codesign` with your own team

## Game files

No `.big` / movie assets are bundled when `skip_assets=true`. After install, copy your own retail Zero Hour files into the app Documents / Files folder as documented by the upstream port, or rebuild with assets only on a private machine you own.

## Notes

- Engine-only IPA (no game data) is what CI produces by default.
- Known iOS limits still apply (memory pressure on long sessions, etc.).
- Based on the GeneralsX / ammaarreshi iOS port lineage; MYSOREZ Android features are not in this IPA.
