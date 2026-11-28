#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/app/build}"
OUT_DIR="${2:-$ROOT_DIR/app/out}"
VERSION="${3:-1.0.0}"

BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"
mkdir -p "$OUT_DIR"
OUT_DIR="$(cd "$OUT_DIR" && pwd)"

STAGE="$OUT_DIR/stage-macos"
APP_DIR="$STAGE/ULille Studio.app"
rm -rf "$STAGE"
mkdir -p "$APP_DIR/Contents/MacOS" "$APP_DIR/Contents/Frameworks" "$APP_DIR/Contents/Resources/assets"

cp "$BUILD_DIR/ulille-studio" "$APP_DIR/Contents/MacOS/ulille-studio"
cp "$BUILD_DIR/ulille-gen" "$STAGE/ulille-gen"
if [ -f "$BUILD_DIR/libpdfium.dylib" ]; then
  cp "$BUILD_DIR/libpdfium.dylib" "$APP_DIR/Contents/Frameworks/libpdfium.dylib"
fi

cp -R "$ROOT_DIR/tex" "$APP_DIR/Contents/Resources/assets/tex"
cp -R "$ROOT_DIR/img" "$APP_DIR/Contents/Resources/assets/img"
cp -R "$ROOT_DIR/fonts" "$APP_DIR/Contents/Resources/assets/fonts"
cp "$ROOT_DIR/LICENSE" "$APP_DIR/Contents/Resources/assets/LICENSE"

cp "$ROOT_DIR/LICENSE" "$STAGE/LICENSE"
cp "$ROOT_DIR/README" "$STAGE/README"
cp "$ROOT_DIR/LISEZMOI" "$STAGE/LISEZMOI"
if [ -f "$ROOT_DIR/THIRD_PARTY.md" ]; then
  cp "$ROOT_DIR/THIRD_PARTY.md" "$STAGE/THIRD_PARTY.md"
fi

cat > "$APP_DIR/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleDevelopmentRegion</key>
  <string>fr</string>
  <key>CFBundleExecutable</key>
  <string>ulille-studio</string>
  <key>CFBundleIdentifier</key>
  <string>fr.univ-lille.ulille-studio</string>
  <key>CFBundleInfoDictionaryVersion</key>
  <string>6.0</string>
  <key>CFBundleName</key>
  <string>ULille Studio</string>
  <key>CFBundlePackageType</key>
  <string>APPL</string>
  <key>CFBundleShortVersionString</key>
  <string>${VERSION}</string>
  <key>CFBundleVersion</key>
  <string>${VERSION}</string>
  <key>LSMinimumSystemVersion</key>
  <string>14.0</string>
  <key>NSHighResolutionCapable</key>
  <true/>
</dict>
</plist>
EOF

mkdir -p "$OUT_DIR"
ARCHIVE="$OUT_DIR/ULille-Studio-${VERSION}-macos-arm64.zip"
rm -f "$ARCHIVE"
(cd "$STAGE" && ditto -c -k --sequesterRsrc --keepParent . "$ARCHIVE")
echo "Archive macOS generee : $ARCHIVE"
ls -lh "$ARCHIVE"
