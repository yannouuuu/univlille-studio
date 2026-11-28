#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/ulille-latex-test.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

# Sur macOS, TeX Live est dans /Library/TeX/texbin (evite un eventuel reste MiKTeX dans /usr/local/bin).
LUALATEX_BIN=""
if [ -x /Library/TeX/texbin/lualatex ]; then
  LUALATEX_BIN="/Library/TeX/texbin/lualatex"
elif command -v lualatex >/dev/null 2>&1; then
  LUALATEX_BIN="$(command -v lualatex)"
fi

TECTONIC_BIN=""
if command -v tectonic >/dev/null 2>&1; then
  TECTONIC_BIN="$(command -v tectonic)"
fi

if [ -z "$LUALATEX_BIN" ] && [ -z "$TECTONIC_BIN" ]; then
  echo "Erreur: ni lualatex ni tectonic trouve" >&2
  exit 1
fi

HISTORICAL=(
  exRapportULille
  exLettreULille
  exCompteRenduULille
  exPrezULille
)

# 1) Test des 4 exemples historiques (fonts a plat dans le dossier de travail pour Tectonic/fontspec)
HIST_LUA="$WORK_DIR/hist_lua"
HIST_TEC="$WORK_DIR/hist_tec"
mkdir -p "$HIST_LUA" "$HIST_TEC"
for dir in "$HIST_LUA" "$HIST_TEC"; do
  cp "$ROOT_DIR"/tex/*.sty "$dir"/
  cp "$ROOT_DIR"/img/* "$dir"/
  cp "$ROOT_DIR"/doc/*.tex "$dir"/
  find "$ROOT_DIR/fonts" \( -name '*.otf' -o -name '*.ttf' \) -exec cp {} "$dir"/ \;
done

if [ -n "$LUALATEX_BIN" ]; then
  echo "=== LuaLaTeX ($LUALATEX_BIN) : 4 exemples historiques ==="
  (
    cd "$HIST_LUA"
    for name in "${HISTORICAL[@]}"; do
      "$LUALATEX_BIN" -interaction=nonstopmode -halt-on-error "${name}.tex" > "${name}.lua.log" 2>&1
      "$LUALATEX_BIN" -interaction=nonstopmode -halt-on-error "${name}.tex" >> "${name}.lua.log" 2>&1
      [ -s "${name}.pdf" ] || { echo "FAIL LuaLaTeX: ${name}"; tail -25 "${name}.lua.log"; exit 1; }
      echo "PASS LuaLaTeX: ${name}.pdf ($(wc -c < "${name}.pdf" | tr -d ' ') bytes)"
    done
  )
fi

if [ -n "$TECTONIC_BIN" ]; then
  echo "=== Tectonic ($TECTONIC_BIN) : 4 exemples historiques ==="
  (
    cd "$HIST_TEC"
    for name in "${HISTORICAL[@]}"; do
      "$TECTONIC_BIN" -X compile "${name}.tex" > "${name}.tec.log" 2>&1
      [ -s "${name}.pdf" ] || { echo "FAIL Tectonic: ${name}"; tail -25 "${name}.tec.log"; exit 1; }
      echo "PASS Tectonic: ${name}.pdf ($(wc -c < "${name}.pdf" | tr -d ' ') bytes)"
    done
  )
fi

# 2) Test du projet autonome style (img/ + fonts/ a plat dans leurs sous-dossiers)
STYLE_LUA="$WORK_DIR/style_lua"
STYLE_TEC="$WORK_DIR/style_tec"
mkdir -p "$STYLE_LUA/img" "$STYLE_LUA/fonts" "$STYLE_TEC/img" "$STYLE_TEC/fonts"
for dir in "$STYLE_LUA" "$STYLE_TEC"; do
  cp "$ROOT_DIR"/tex/*.sty "$dir"/
  cp "$ROOT_DIR"/img/* "$dir/img/"
  cp "$ROOT_DIR"/fonts/Marianne/"fontes desktop"/Marianne-{Regular,Bold,RegularItalic,BoldItalic}.otf "$dir/fonts/"
  cp "$ROOT_DIR"/fonts/Spectral/Spectral-{Regular,Bold,Italic,BoldItalic}.ttf "$dir/fonts/"
  cp "$ROOT_DIR/doc/exStyleULille.tex" "$dir/"
done

if [ -n "$LUALATEX_BIN" ]; then
  echo "=== LuaLaTeX : exStyleULille (projet autonome fontdir=fonts) ==="
  (
    cd "$STYLE_LUA"
    "$LUALATEX_BIN" -interaction=nonstopmode -halt-on-error exStyleULille.tex > exStyleULille.lua.log 2>&1
    "$LUALATEX_BIN" -interaction=nonstopmode -halt-on-error exStyleULille.tex >> exStyleULille.lua.log 2>&1
    [ -s exStyleULille.pdf ] || { echo "FAIL LuaLaTeX: exStyleULille"; tail -30 exStyleULille.lua.log; exit 1; }
    echo "PASS LuaLaTeX: exStyleULille.pdf ($(wc -c < exStyleULille.pdf | tr -d ' ') bytes)"
  )
fi

if [ -n "$TECTONIC_BIN" ]; then
  echo "=== Tectonic : exStyleULille (projet autonome fontdir=fonts) ==="
  (
    cd "$STYLE_TEC"
    "$TECTONIC_BIN" -X compile exStyleULille.tex > exStyleULille.tec.log 2>&1
    [ -s exStyleULille.pdf ] || { echo "FAIL Tectonic: exStyleULille"; tail -30 exStyleULille.tec.log; exit 1; }
    echo "PASS Tectonic: exStyleULille.pdf ($(wc -c < exStyleULille.pdf | tr -d ' ') bytes)"
  )
fi

echo "ALL LATEX TESTS PASSED"
