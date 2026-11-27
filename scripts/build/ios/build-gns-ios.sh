#!/bin/bash
# Build GameNetworkingSockets for iphoneos arm64 (Phase 3).
# Output: deps/ios/GameNetworkingSockets/{lib,include}
# Enable in CMake with -DSAGE_IOS_GNS=ON after this succeeds.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
OUT="${ROOT}/deps/ios/GameNetworkingSockets"
SRC="${GNS_SRC:-${ROOT}/deps/GameNetworkingSockets}"
IOS_SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
MIN_IOS="${GX_IOS_MIN:-16.0}"

if [[ ! -d "${SRC}" ]]; then
  echo "Clone ValveSoftware/GameNetworkingSockets into deps/GameNetworkingSockets first:"
  echo "  git clone --depth 1 https://github.com/ValveSoftware/GameNetworkingSockets.git deps/GameNetworkingSockets"
  exit 1
fi

mkdir -p "${OUT}/lib" "${OUT}/include"
BUILD="${ROOT}/build/gns-ios"
cmake -S "${SRC}" -B "${BUILD}" \
  -G Ninja \
  -DCMAKE_SYSTEM_NAME=iOS \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="${MIN_IOS}" \
  -DCMAKE_OSX_SYSROOT="${IOS_SDK}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_STATIC_LIB=ON \
  -DBUILD_SHARED_LIB=OFF \
  -DUSE_STEAMWEBRTC=OFF
cmake --build "${BUILD}"
# Install/copy artifacts (layout varies by GNS version)
find "${BUILD}" -name 'libGameNetworkingSockets*.a' -exec cp {} "${OUT}/lib/" \;
if [[ -d "${SRC}/include" ]]; then
  rsync -a "${SRC}/include/" "${OUT}/include/"
fi
echo "Staged GNS under ${OUT} — reconfigure with -DSAGE_IOS_GNS=ON"
