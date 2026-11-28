# ULille Studio — Handoff Mainteneur

Document de passation technique pour la maintenance et l'évolution d'ULille Studio (interfaces natives par plateforme).

---

## 1. Vue d'ensemble du dépôt

```text
tex/                  Styles LaTeX historiques (Pierre Boulet) + ulille-config.sty
img/, fonts/          Logos PDF vectoriels, fonds Beamer, polices Marianne & Spectral
doc/                  Exemples historiques + doc/exStyleULille.tex
docs/
  screenshots/        Captures macOS Liquid Glass (macos/) & Linux ShadCN (linux-shadcn/)
  build-log.md        Journal chronologique des phases & refonte UI native
  HANDOFF.md          Ce document
scripts/
  test-latex.sh       Suite de non-régression LuaLaTeX + Tectonic (10 compilations)
  build-macos-swift.sh Compilation CMake (capi) + swiftc SwiftUI Liquid Glass (.app)
  package-*.sh/.ps1   Packaging macOS arm64, Windows x64, Linux x64
app/
  CMakeLists.txt      FetchContent cilo + civue, ulille_core, ulille_capi, ulille_core_shared, ulille-gen, ulille-studio
  cmake/pdfium.cmake  Téléchargement/cache PDFium chromium/8179 (cible Linux civue)
  src/capi/           Pont C99 plat (ulille_capi.h / ulille_capi.c) pour Swift & WinUI 3
  macos/              Application native SwiftUI Liquid Glass + PDFKit (ULilleStudioMac)
  windows/            Application native WinUI 3 (.NET 8 + Windows App SDK 1.7 + Mica)
  src/ui/             Interface Linux ShadCN UI sur civue (tokens inspirés de Quarrel)
  third_party/        cJSON v1.7.19 (MIT) & miniz 3.1.2 (MIT)
  assets/icons/       28 SVG officiels Lucide 1.83.0 + LICENSE
  tests/              6 exécutables CTest (dont test_capi)
```

---

## 2. Décisions d'architecture clés

1. **Un cœur C2y unique, trois interfaces natives** :
   - `ulille_capi.h` expose un header 100 % C99 (sans `nullptr` ni `constexpr`) importé directement par `swiftc` sur macOS (liaison statique `libulille_capi.a`) et par P/Invoke sur Windows (`ulille_core.dll`).
   - **macOS** : SwiftUI avec APIs Liquid Glass (`macOS 26+/27+` sous `#if compiler(>=6.2)` et repli `.regularMaterial` sur Xcode 16 / macOS 15), `PDFKit.PDFView` et capsule HUD flottante.
   - **Windows** : WinUI 3 unpackaged (`WindowsPackageType=None`, `WindowsAppSDKSelfContained=true`), `MicaBackdrop`, `ColorPicker` natif et rendu `Windows.Data.Pdf.PdfDocument`.
   - **Linux** : `civue` redessiné en **ShadCN UI** Neutral (cadre `#171717`/`#F5F5F5`, surface `#0A0A0A`/`#FFFFFF`, interrupteurs `32×18 px`, boutons `36 px` `rounded(lg)`), plus aperçu PDFium.
2. **Rétrocompatibilité LaTeX stricte** :
   - `tex/ulille-config.sty` via `kvoptions` ; aucun changement visuel des 4 styles historiques sans chargement explicite.
3. **Compilation LaTeX sécurisée** :
   - Aucun appel à `system()` ; `posix_spawn` (avec garde `__builtin_available(macOS 26.0, *)` + `ULILLE_HAS_SPAWN_ADDCHDIR` pour compatibilité Xcode 16 et 27) ou `CreateProcessW`.

---

## 3. Points d'attention & limites connues

- **Licence `civue` / `cilo`** : les dépôts amont n'ont pas de fichier `LICENSE` (documenté dans [`THIRD_PARTY.md`](../THIRD_PARTY.md)). Les binaires SwiftUI macOS et WinUI 3 Windows n'embarquent pas `civue` (uniquement `cilo`, statique/DLL) ; la cible Linux `ulille-studio` utilise les deux.
- **Signature / notarisation** : archives CI non signées/notarisées (Gatekeeper/SmartScreen).
- **Linux Wayland** : validé en compilation + CTest + rendu headless (`ubuntu-24.04` CI, `continue-on-error: true`), classé *best-effort*.

---

## 4. Flux CI & Release

- Workflow [`.github/workflows/ci.yml`](../.github/workflows/ci.yml) :
  - `macOS Apple Silicon` (`macos-15`) : CTest 6/6, `ulille-gen`, `build-macos-swift.sh` + `--capture-demo`, archive `ULille-Studio-<ver>-macos-arm64.zip`.
  - `Windows x64 (MSYS2 CLANG64)` (`windows-latest`) : `ulille_core.dll` + CTest 6/6 + `dotnet publish` WinUI 3 + `package-windows.ps1`, archive `ULille-Studio-<ver>-windows-x64.zip`.
  - `Linux Wayland x64 (best-effort)` (`ubuntu-24.04`) : `ulille-studio` (ShadCN `civue`) + CTest 6/6 + headless checks + `package-linux.sh`, archive `ULille-Studio-<ver>-linux-x64.tar.gz`.
- **Attention** : ne jamais pousser vers `upstream` (`gitlab.univ-lille.fr`) ; toujours cibler `origin`.
