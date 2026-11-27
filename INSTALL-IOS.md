# Install Generals ZH on iPhone / iPad

## Why it "crashes" on open

Two common causes:

1. **Installed without a proper re-sign** — iOS kills unsigned apps instantly. Use AltStore, SideStore, TrollStore, or Scarlet/Esign that **deep-signs** the app *and* every dylib in `Frameworks/`.
2. **Empty `GameData` in the IPA** — the engine then looks for retail `.big` files inside the app bundle and dies. Engine-only builds must **not** include `GameData/`; put your game files in **Documents** instead.

## Install steps

1. Install the IPA with a resign tool (not just “open the file”).
2. On the device: **Settings → General → VPN & Device Management** → trust the certificate (AltStore/SideStore).
3. Open the **Files** app → **On My iPhone/iPad** → **Generals ZH**.
4. Copy your retail Zero Hour files into that Documents folder:
   - all `*.big` archives (base Generals + Zero Hour)
   - `Data/` folder if you have it
   - optional: `fonts/` (Liberation renamed as `arial.ttf`, etc.), `dxvk.conf`
5. Launch **Generals ZH** again.

Crash log (if it still dies): Files → Generals ZH → `generals-stderr.log`.

## Check the IPA before install

```text
unzip -l GeneralsZH-iOS.ipa | head
```

Must show `Payload/GeneralsXZH.app/...`  
Must **not** show `Payload/GeneralsXZH.app/GameData/` unless you bundled real `.big` files.
