#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/app/build}"
OUT_DIR="${2:-$ROOT_DIR/app/out}"
VERSION="${3:-1.0.0}"

if [[ ! -d "$BUILD_DIR/ULille Studio.app" ]]; then
  bash "$ROOT_DIR/scripts/build-macos-swift.sh" "$BUILD_DIR"
fi

STAGE="$OUT_DIR/stage-macos"
rm -rf "$STAGE"
mkdir -p "$STAGE" "$OUT_DIR"

cp -R "$BUILD_DIR/ULille Studio.app" "$STAGE/ULille Studio.app"
/usr/libexec/PlistBuddy -c "Set :CFBundleShortVersionString $VERSION" \
  "$STAGE/ULille Studio.app/Contents/Info.plist" >/dev/null 2>&1 || true
codesign --force --sign - "$STAGE/ULille Studio.app" >/dev/null 2>&1 || true

cp "$ROOT_DIR/LICENSE" "$STAGE/"
cp "$ROOT_DIR/README" "$STAGE/"
cp "$ROOT_DIR/LISEZMOI" "$STAGE/"
if [[ -f "$ROOT_DIR/THIRD_PARTY.md" ]]; then
  cp "$ROOT_DIR/THIRD_PARTY.md" "$STAGE/"
fi

ARCHIVE="$OUT_DIR/ULille-Studio-${VERSION}-macos-arm64.zip"
rm -f "$ARCHIVE"
ditto -c -k --norsrc --sequesterRsrc "$STAGE" "$ARCHIVE"
echo "Archive macOS generee : $ARCHIVE"
ls -lh "$ARCHIVE"
