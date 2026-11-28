#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/app/build}"
SWIFT_SRC_DIR="$ROOT_DIR/app/macos/Sources/ULilleStudioMac"
BRIDGING_HEADER="$ROOT_DIR/app/src/capi/ulille_capi.h"
APP_BUNDLE="$BUILD_DIR/ULille Studio.app"
MIN_MACOS="${ULILLE_MACOS_MIN:-15.0}"

echo "=== Configuration CMake (ulille_core + ulille_capi + ulille-gen) ==="
cmake -S "$ROOT_DIR/app" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DULILLE_BUILD_STUDIO=OFF \
  -DULILLE_BUILD_TESTS=ON \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN_MACOS"
cmake --build "$BUILD_DIR" --target ulille_capi ulille-gen

CILO_LIB=""
for cand in \
  "$BUILD_DIR/_deps/cilo-build/libcilo.a" \
  "$BUILD_DIR/libcilo.a"; do
  if [[ -f "$cand" ]]; then
    CILO_LIB="$cand"
    break
  fi
done
if [[ -z "$CILO_LIB" ]]; then
  echo "Erreur: libcilo.a introuvable dans $BUILD_DIR" >&2
  exit 1
fi

SDK_PATH="$(xcrun --show-sdk-path)"
TARGET="arm64-apple-macosx${MIN_MACOS}"

SWIFT_OUT="$BUILD_DIR/ULilleStudioMac"
rm -rf "$APP_BUNDLE"
mkdir -p "$APP_BUNDLE/Contents/MacOS" "$APP_BUNDLE/Contents/Resources/assets"

echo "=== Compilation SwiftUI Liquid Glass ($TARGET) ==="
SWIFT_FILES=()
while IFS= read -r -d '' f; do
  SWIFT_FILES+=("$f")
done < <(find "$SWIFT_SRC_DIR" -name '*.swift' -print0 | sort -z)

xcrun swiftc \
  -O \
  -parse-as-library \
  -target "$TARGET" \
  -sdk "$SDK_PATH" \
  -import-objc-header "$BRIDGING_HEADER" \
  -I "$ROOT_DIR/app/src" \
  "${SWIFT_FILES[@]}" \
  "$BUILD_DIR/libulille_capi.a" \
  "$BUILD_DIR/libulille_core.a" \
  "$BUILD_DIR/libulille_third_party.a" \
  "$CILO_LIB" \
  -framework SwiftUI \
  -framework AppKit \
  -framework PDFKit \
  -framework UniformTypeIdentifiers \
  -framework CoreText \
  -o "$SWIFT_OUT"

cp "$SWIFT_OUT" "$APP_BUNDLE/Contents/MacOS/ULilleStudio"
cp "$BUILD_DIR/ulille-gen" "$APP_BUNDLE/Contents/MacOS/ulille-gen"

cp -R "$ROOT_DIR/tex" "$APP_BUNDLE/Contents/Resources/assets/"
cp -R "$ROOT_DIR/img" "$APP_BUNDLE/Contents/Resources/assets/"
cp -R "$ROOT_DIR/fonts" "$APP_BUNDLE/Contents/Resources/assets/"
cp "$ROOT_DIR/LICENSE" "$APP_BUNDLE/Contents/Resources/assets/"

cat > "$APP_BUNDLE/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleDevelopmentRegion</key><string>fr</string>
  <key>CFBundleExecutable</key><string>ULilleStudio</string>
  <key>CFBundleIdentifier</key><string>fr.univlille.unofficial.studio</string>
  <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
  <key>CFBundleName</key><string>ULille Studio</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>1.0.0</string>
  <key>CFBundleVersion</key><string>1</string>
  <key>LSMinimumSystemVersion</key><string>15.0</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST

codesign --force --sign - "$APP_BUNDLE" >/dev/null 2>&1 || true
echo "Bundle macOS SwiftUI genere : $APP_BUNDLE"
