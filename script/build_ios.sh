#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build/ios-device"
GAME_DIR="${PT_IOS_GAME_DIR:-}"
VENDOR="$ROOT/build/vendor"
mkdir -p "$VENDOR" "$BUILD"
ARCHIVE="$VENDOR/MoltenVK-ios.tar"
HASH=b5d947b1660e6e9fed40b9cd2387e160aaab9e80b775c0cef7e14059405178c1
if ! echo "$HASH  $ARCHIVE" | shasum -a 256 -c - >/dev/null 2>&1; then
  curl --fail --location --retry 3 https://github.com/KhronosGroup/MoltenVK/releases/download/v1.4.2/MoltenVK-ios.tar -o "$ARCHIVE.download"
  echo "$HASH  $ARCHIVE.download" | shasum -a 256 -c -
  mv "$ARCHIVE.download" "$ARCHIVE"
fi
if [ ! -d "$VENDOR/MoltenVK" ]; then tar -xf "$ARCHIVE" -C "$VENDOR"; fi
# Homebrew lives under /opt/homebrew on Apple Silicon and /usr/local on Intel.
# Keep all host-tool lookups architecture-independent; the actual app target remains arm64 iOS.
BREW_PREFIX="$(brew --prefix)"
for TOOL in "${BREW_PREFIX}/include/vulkan/vulkan.h" "${BREW_PREFIX}/lib/libvulkan.dylib" "${BREW_PREFIX}/bin/glslc"; do
  if [ ! -e "$TOOL" ]; then
    echo "Missing Vulkan build dependency: $TOOL" >&2
    exit 1
  fi
done

# Let CMake FetchContent validate the pinned revisions itself. A source override
# pointing into an old cached checkout silently ignores GIT_TAG upgrades.
# Clear previous overrides in the existing local iOS CMake cache.

cmake -S "$ROOT" -B "$BUILD" -G Ninja -U 'FETCHCONTENT_SOURCE_DIR_*' \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_SYSTEM_PROCESSOR=arm64 \
  -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=18.0 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_SCAN_FOR_MODULES=OFF \
  -DVulkan_INCLUDE_DIR="${BREW_PREFIX}/include" \
  -DVulkan_LIBRARY="${BREW_PREFIX}/lib/libvulkan.dylib" \
  -DVulkan_GLSLC_EXECUTABLE="${BREW_PREFIX}/bin/glslc" \
  -DFETCHCONTENT_BASE_DIR="$BUILD/_deps" \
  -DPT_MOLTENVK_ROOT="$VENDOR/MoltenVK" \
  -DPT_IOS_GAME_DIR="$GAME_DIR" \
  -DPT_UPSCALERS=OFF -DPT_OPENXR=OFF -DPT_METALFX=ON
cmake --build "$BUILD" --target pt -j 4
INFO_PLIST="$BUILD/PT.app/Info.plist"
for KEY in UIFileSharingEnabled LSSupportsOpeningDocumentsInPlace; do
  VALUE="$(/usr/libexec/PlistBuddy -c "Print :$KEY" "$INFO_PLIST" 2>/dev/null || true)"
  if [ "$VALUE" != "true" ]; then
    echo "iOS Files app integration is broken: $KEY must be true in $INFO_PLIST (got '$VALUE')" >&2
    exit 1
  fi
done
echo "Verified Files app sharing: UIFileSharingEnabled and LSSupportsOpeningDocumentsInPlace"
# The engine version and Info.plist must use the same release identity.
python3 - "$INFO_PLIST" "$BUILD/generated/pt_version.h" <<'PY'
import pathlib, plistlib, re, sys
info = plistlib.loads(pathlib.Path(sys.argv[1]).read_bytes())
header = pathlib.Path(sys.argv[2]).read_text()
match = re.search(r'^#define PT_VERSION "([^\"]+)"
python3 "$ROOT/script/audit_nojit.py" "$BUILD/PT.app" > "$ROOT/build/ios-validation.json"
if [ -n "$GAME_DIR" ]; then
  OUTPUT="$ROOT/dist/PT-iOS-with-game-unsigned.ipa"
else
  OUTPUT="$ROOT/dist/PT-iOS-unsigned.ipa"
fi
python3 "$ROOT/script/package_ios.py" "$BUILD/PT.app" "$OUTPUT"
, header, re.M)
assert match and match.group(1) == info['CFBundleShortVersionString'], 'Engine and bundle version mismatch'
assert info['CFBundleDisplayName'] == 'RE:P.T.', 'Unexpected display name'
assert info['CFBundleIdentifier'] == 'dev.local.pt.ios', 'Unexpected bundle identifier'
assert (pathlib.Path(sys.argv[1]).parent / 'Licenses' / 'PORT-LICENSE.txt').is_file(), 'Missing license'
assert (pathlib.Path(sys.argv[1]).parent / 'Licenses' / 'CREDITS.txt').is_file(), 'Missing credits'
print('Verified RE:P.T. version:', match.group(1), 'bundle build:', info['CFBundleVersion'])
PY
python3 "$ROOT/script/audit_nojit.py" "$BUILD/PT.app" > "$ROOT/build/ios-validation.json"
if [ -n "$GAME_DIR" ]; then
  OUTPUT="$ROOT/dist/PT-iOS-with-game-unsigned.ipa"
else
  OUTPUT="$ROOT/dist/PT-iOS-unsigned.ipa"
fi
python3 "$ROOT/script/package_ios.py" "$BUILD/PT.app" "$OUTPUT"
