#!/bin/bash
# Assemble a valid UNSIGNED .ipa from the cmake ios-vulkan .app output.
# Does not codesign. Sideload tools (AltStore/SideStore/TrollStore) must resign.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
BUILD_DIR="${ROOT}/build/ios-vulkan"
APP_SRC="${BUILD_DIR}/GeneralsMD/GeneralsXZH.app"
STAGE="${BUILD_DIR}/unsigned-stage"
APP="${STAGE}/Payload/GeneralsXZH.app"
OUT_IPA="${BUILD_DIR}/GeneralsZH-iOS.ipa"
BUNDLE_ID="${GX_BUNDLE_ID:-com.cnc.generalszh}"
MVK_FRAMEWORK="${GX_MOLTENVK:-${HOME}/GeneralsX/MoltenVK/MoltenVK/MoltenVK/dynamic/MoltenVK.xcframework/ios-arm64/MoltenVK.framework}"
FONTS_SRC="${GX_FONTS:-${HOME}/GeneralsX/ios-staging/fonts}"
CONFIG_SRC="${ROOT}/ios/config"
ICON_SRC="${ROOT}/ios/Stub/Assets.xcassets/AppIcon.appiconset/icon.png"

if [[ ! -f "${APP_SRC}/GeneralsXZH" ]]; then
  echo "ERROR: engine binary missing at ${APP_SRC}/GeneralsXZH"
  exit 1
fi

rm -rf "${STAGE}"
mkdir -p "${APP}/Frameworks"

cp "${APP_SRC}/GeneralsXZH" "${APP}/GeneralsXZH"
chmod +x "${APP}/GeneralsXZH"

# Runtime dylibs
DXVK_BUILD="${BUILD_DIR}/_deps/dxvk-build-macos"
for lib in \
  "${DXVK_BUILD}/src/d3d8/libdxvk_d3d8.0.dylib" \
  "${DXVK_BUILD}/src/d3d9/libdxvk_d3d9.0.dylib" \
  "${BUILD_DIR}/_deps/sdl3-build/libSDL3.0.dylib" \
  "${BUILD_DIR}/_deps/sdl3_image-build/libSDL3_image.0.dylib" \
  "${BUILD_DIR}/_deps/openal_soft-build/libopenal.1.24.2.dylib" \
  "${BUILD_DIR}/libgamespy.dylib"; do
  if [[ -f "${lib}" ]]; then
    cp "${lib}" "${APP}/Frameworks/"
    echo "  embedded $(basename "${lib}")"
  else
    echo "  (missing optional/required later: $(basename "${lib}"))"
  fi
done
if [[ -f "${APP}/Frameworks/libopenal.1.24.2.dylib" ]]; then
  mv "${APP}/Frameworks/libopenal.1.24.2.dylib" "${APP}/Frameworks/libopenal.1.dylib"
fi

if [[ -d "${MVK_FRAMEWORK}" ]]; then
  cp -R "${MVK_FRAMEWORK}" "${APP}/Frameworks/"
  echo "  embedded MoltenVK.framework"
else
  # CI may already have copied frameworks into APP_SRC
  if [[ -d "${APP_SRC}/Frameworks/MoltenVK.framework" ]]; then
    cp -R "${APP_SRC}/Frameworks/." "${APP}/Frameworks/"
    echo "  copied Frameworks/ from cmake .app"
  else
    echo "ERROR: MoltenVK.framework not found"
    exit 1
  fi
fi

# If cmake .app already had frameworks, prefer merging any missing ones
if [[ -d "${APP_SRC}/Frameworks" ]]; then
  for f in "${APP_SRC}/Frameworks/"*; do
    base="$(basename "$f")"
    if [[ ! -e "${APP}/Frameworks/${base}" ]]; then
      cp -R "$f" "${APP}/Frameworks/"
      echo "  merged ${base}"
    fi
  done
fi

install_name_tool -add_rpath "@executable_path/Frameworks" "${APP}/GeneralsXZH" 2>/dev/null || true

# Real iOS Info.plist (resolved — no Xcode $(VAR) placeholders)
cat > "${APP}/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CADisableMinimumFrameDurationOnPhone</key>
	<true/>
	<key>CFBundleDevelopmentRegion</key>
	<string>en</string>
	<key>CFBundleDisplayName</key>
	<string>Generals ZH</string>
	<key>CFBundleExecutable</key>
	<string>GeneralsXZH</string>
	<key>CFBundleIdentifier</key>
	<string>${BUNDLE_ID}</string>
	<key>CFBundleInfoDictionaryVersion</key>
	<string>6.0</string>
	<key>CFBundleName</key>
	<string>GeneralsXZH</string>
	<key>CFBundlePackageType</key>
	<string>APPL</string>
	<key>CFBundleShortVersionString</key>
	<string>1.04</string>
	<key>CFBundleVersion</key>
	<string>10</string>
	<key>LSRequiresIPhoneOS</key>
	<true/>
	<key>LSSupportsOpeningDocumentsInPlace</key>
	<true/>
	<key>MinimumOSVersion</key>
	<string>16.0</string>
	<key>NSLocalNetworkUsageDescription</key>
	<string>Used for LAN multiplayer game discovery.</string>
	<key>UIApplicationSupportsIndirectInputEvents</key>
	<true/>
	<key>UIFileSharingEnabled</key>
	<true/>
	<key>UILaunchStoryboardName</key>
	<string></string>
	<key>UIRequiresFullScreen</key>
	<true/>
	<key>UIStatusBarHidden</key>
	<true/>
	<key>UISupportedInterfaceOrientations</key>
	<array>
		<string>UIInterfaceOrientationLandscapeLeft</string>
		<string>UIInterfaceOrientationLandscapeRight</string>
	</array>
	<key>UISupportedInterfaceOrientations~ipad</key>
	<array>
		<string>UIInterfaceOrientationLandscapeLeft</string>
		<string>UIInterfaceOrientationLandscapeRight</string>
	</array>
	<key>UIDeviceFamily</key>
	<array>
		<integer>1</integer>
		<integer>2</integer>
	</array>
	<key>CFBundleIcons</key>
	<dict>
		<key>CFBundlePrimaryIcon</key>
		<dict>
			<key>CFBundleIconFiles</key>
			<array>
				<string>AppIcon60x60</string>
			</array>
		</dict>
	</dict>
	<key>CFBundleIcons~ipad</key>
	<dict>
		<key>CFBundlePrimaryIcon</key>
		<dict>
			<key>CFBundleIconFiles</key>
			<array>
				<string>AppIcon76x76</string>
				<string>AppIcon83.5x83.5</string>
			</array>
		</dict>
	</dict>
	<key>UIViewControllerBasedStatusBarAppearance</key>
	<false/>
</dict>
</plist>
EOF

# Icons (PNG fallbacks for sideload)
if [[ -f "${ICON_SRC}" ]]; then
  if command -v sips >/dev/null 2>&1; then
    sips -z 120 120 "${ICON_SRC}" --out "${APP}/AppIcon60x60@2x.png" >/dev/null
    sips -z 152 152 "${ICON_SRC}" --out "${APP}/AppIcon76x76@2x.png" >/dev/null
    sips -z 167 167 "${ICON_SRC}" --out "${APP}/AppIcon83.5x83.5@2x.png" >/dev/null
  else
    cp "${ICON_SRC}" "${APP}/AppIcon60x60@2x.png"
    cp "${ICON_SRC}" "${APP}/AppIcon76x76@2x.png"
    cp "${ICON_SRC}" "${APP}/AppIcon83.5x83.5@2x.png"
  fi
  echo "  icons added"
fi

# Stage fonts + default configs into Documents-friendly GameData (engine looks here)
mkdir -p "${APP}/GameData/fonts"
if [[ -d "${FONTS_SRC}" ]]; then
  cp "${FONTS_SRC}"/*.ttf "${APP}/GameData/fonts/" 2>/dev/null || true
fi
# Also copy any fonts staged by the workflow into ios-staging under workspace
if [[ -d "${ROOT}/ios-staging/fonts" ]]; then
  cp "${ROOT}/ios-staging/fonts/"*.ttf "${APP}/GameData/fonts/" 2>/dev/null || true
fi
if [[ -f "${CONFIG_SRC}/dxvk.conf" ]]; then
  cp "${CONFIG_SRC}/dxvk.conf" "${APP}/GameData/dxvk.conf"
fi
if [[ -f "${CONFIG_SRC}/Options.ini" ]]; then
  cp "${CONFIG_SRC}/Options.ini" "${APP}/GameData/DefaultOptions.ini"
fi

# Valid IPA layout: Payload/App.app at zip root
rm -f "${OUT_IPA}"
(
  cd "${STAGE}"
  zip -q -r --symlinks "${OUT_IPA}" Payload
)
echo "Wrote ${OUT_IPA} ($(du -h "${OUT_IPA}" | cut -f1))"
unzip -l "${OUT_IPA}" | head -20
