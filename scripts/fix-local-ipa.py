"""Rebuild a Documents-mode unsigned IPA from the extracted cmake .app.

Must NOT create App.app/GameData/ — that forces bundle-assets mode and crashes
without retail .big files. Users copy game data into the app Documents folder.
"""
import plistlib
import shutil
import zipfile
from pathlib import Path

src_app = Path(
    r"E:\Ahmed\Command & Conquer Generals Zero Hour\artifacts\ipa-inspect\extracted\GeneralsXZH.app"
)
icon = Path(
    r"E:\Ahmed\Command & Conquer Generals Zero Hour\ios\Stub\Assets.xcassets\AppIcon.appiconset\icon.png"
)
cfg = Path(r"E:\Ahmed\Command & Conquer Generals Zero Hour\ios\config")
out_dir = Path(r"E:\Ahmed\Command & Conquer Generals Zero Hour\artifacts\GeneralsZH-iOS-fixed")
stage = out_dir / "stage"
app = stage / "Payload" / "GeneralsXZH.app"
ipa = out_dir / "GeneralsZH-iOS.ipa"

if out_dir.exists():
    shutil.rmtree(out_dir)
app.mkdir(parents=True)

for item in src_app.iterdir():
    # Skip any accidental GameData from prior packaging
    if item.name == "GameData":
        continue
    dest = app / item.name
    if item.is_dir():
        shutil.copytree(item, dest)
    else:
        shutil.copy2(item, dest)

# Remove GameData if copied somehow
gamedata = app / "GameData"
if gamedata.exists():
    shutil.rmtree(gamedata)

info = {
    "CADisableMinimumFrameDurationOnPhone": True,
    "CFBundleDevelopmentRegion": "en",
    "CFBundleDisplayName": "Generals ZH",
    "CFBundleExecutable": "GeneralsXZH",
    "CFBundleIdentifier": "com.cnc.generalszh",
    "CFBundleInfoDictionaryVersion": "6.0",
    "CFBundleName": "GeneralsXZH",
    "CFBundlePackageType": "APPL",
    "CFBundleShortVersionString": "1.04",
    "CFBundleVersion": "11",
    "LSRequiresIPhoneOS": True,
    "LSSupportsOpeningDocumentsInPlace": True,
    "MinimumOSVersion": "16.0",
    "NSLocalNetworkUsageDescription": "Used for LAN multiplayer game discovery.",
    "UIApplicationSupportsIndirectInputEvents": True,
    "UIFileSharingEnabled": True,
    "UILaunchStoryboardName": "",
    "UIRequiresFullScreen": True,
    "UIStatusBarHidden": True,
    "UISupportedInterfaceOrientations": [
        "UIInterfaceOrientationLandscapeLeft",
        "UIInterfaceOrientationLandscapeRight",
    ],
    "UISupportedInterfaceOrientations~ipad": [
        "UIInterfaceOrientationLandscapeLeft",
        "UIInterfaceOrientationLandscapeRight",
    ],
    "UIDeviceFamily": [1, 2],
    "CFBundleIcons": {
        "CFBundlePrimaryIcon": {
            "CFBundleIconFiles": ["AppIcon60x60"],
        }
    },
    "CFBundleIcons~ipad": {
        "CFBundlePrimaryIcon": {
            "CFBundleIconFiles": ["AppIcon76x76", "AppIcon83.5x83.5"],
        }
    },
    "UIViewControllerBasedStatusBarAppearance": False,
}
with open(app / "Info.plist", "wb") as f:
    plistlib.dump(info, f)

if icon.exists():
    shutil.copy2(icon, app / "AppIcon60x60@2x.png")
    shutil.copy2(icon, app / "AppIcon76x76@2x.png")
    shutil.copy2(icon, app / "AppIcon83.5x83.5@2x.png")

defaults = app / "Defaults"
defaults.mkdir(exist_ok=True)
(defaults / "fonts").mkdir(exist_ok=True)
if (cfg / "dxvk.conf").exists():
    shutil.copy2(cfg / "dxvk.conf", defaults / "dxvk.conf")
if (cfg / "Options.ini").exists():
    shutil.copy2(cfg / "Options.ini", defaults / "DefaultOptions.ini")

if ipa.exists():
    ipa.unlink()
with zipfile.ZipFile(ipa, "w", zipfile.ZIP_DEFLATED) as zf:
    for path in (stage / "Payload").rglob("*"):
        if path.is_file():
            zf.write(path, path.relative_to(stage).as_posix())

print("Wrote", ipa, "size_mb", round(ipa.stat().st_size / 1024 / 1024, 2))
with zipfile.ZipFile(ipa) as zf:
    names = zf.namelist()
    assert any(n.startswith("Payload/") for n in names)
    assert not any("/GameData/" in n for n in names), "GameData must be absent for Documents mode"
print("OK: Documents-mode IPA (no GameData)")
print("Install via AltStore/SideStore/TrollStore (must re-sign).")
print("Then copy Zero Hour .big files + Data/ into the app Documents in Files.")
