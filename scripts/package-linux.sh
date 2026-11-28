#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/app/build-linux}"
OUT_DIR="${2:-$ROOT_DIR/app/out}"
VERSION="${3:-1.0.0}"

BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"
mkdir -p "$OUT_DIR"
OUT_DIR="$(cd "$OUT_DIR" && pwd)"

STAGE="$OUT_DIR/stage-linux/ulille-studio-${VERSION}-linux-x64"
rm -rf "$STAGE"
mkdir -p "$STAGE/assets"

cp "$BUILD_DIR/ulille-studio" "$STAGE/ulille-studio"
cp "$BUILD_DIR/ulille-gen" "$STAGE/ulille-gen"
if [ -f "$BUILD_DIR/libpdfium.so" ]; then
  cp "$BUILD_DIR/libpdfium.so" "$STAGE/libpdfium.so"
fi

cp -R "$ROOT_DIR/tex" "$STAGE/assets/tex"
cp -R "$ROOT_DIR/img" "$STAGE/assets/img"
cp -R "$ROOT_DIR/fonts" "$STAGE/assets/fonts"
cp "$ROOT_DIR/LICENSE" "$STAGE/assets/LICENSE"

cp "$ROOT_DIR/LICENSE" "$STAGE/LICENSE"
cp "$ROOT_DIR/README" "$STAGE/README"
cp "$ROOT_DIR/LISEZMOI" "$STAGE/LISEZMOI"
if [ -f "$ROOT_DIR/THIRD_PARTY.md" ]; then
  cp "$ROOT_DIR/THIRD_PARTY.md" "$STAGE/THIRD_PARTY.md"
fi

cat > "$STAGE/ulille-studio.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=ULille Studio
Comment=Générateur LaTeX Université de Lille (outil non officiel)
Exec=ulille-studio
Terminal=false
Categories=Office;Publishing;
EOF

mkdir -p "$OUT_DIR"
ARCHIVE="$OUT_DIR/ULille-Studio-${VERSION}-linux-x64.tar.gz"
rm -f "$ARCHIVE"
tar czf "$ARCHIVE" -C "$OUT_DIR/stage-linux" "ulille-studio-${VERSION}-linux-x64"
echo "Archive Linux generee : $ARCHIVE"
ls -lh "$ARCHIVE"
