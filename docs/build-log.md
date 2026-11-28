# ULille Studio — Build Log

> Outil non officiel, non affilié à l'Université de Lille.
> Basé sur les styles LaTeX de Pierre Boulet (`https://gitlab.univ-lille.fr/pierre.boulet/ulille-latex`, GPLv3).

---

## Phase 1 — Import upstream & Baseline

- **Upstream** : `https://gitlab.univ-lille.fr/pierre.boulet/ulille-latex` (`upstream/master` = `1ac37d8212975db71e6f4cb8a29cb47e03a6057a`)
- **Dépôt cible** : `https://github.com/yannouuuu/univlille-studio.git` (`main`)
- **Environnement de référence** :
  - macOS 27.2.1 (arm64 Apple silicon)
  - Clang : Homebrew Clang 23.1.5 (`/opt/homebrew/opt/llvm/bin/clang`)
  - CMake 4.5.1, Ninja
  - Tectonic 0.17.0
  - LuaLaTeX : TeX Live 2026 (`/Library/TeX/texbin/lualatex`, LuaHBTeX 1.24.0) — note : `/usr/local/bin/lualatex` pointe vers un reste MiKTeX sans format `lualatex.fmt`, donc les scripts utilisent prioritairement `/Library/TeX/texbin/lualatex`.

### Résultats baseline (4 exemples historiques)

| Document | LuaLaTeX (TeX Live 2026) | Taille PDF | Tectonic 0.17.0 | Taille PDF |
|---|---|---|---|---|
| `doc/exRapportULille.tex` | PASS (`exit=0`) | 41 805 o | PASS (`exit=0`) | 38 360 o |
| `doc/exLettreULille.tex` | PASS (`exit=0`) | 17 392 o | PASS (`exit=0`) | 15 855 o |
| `doc/exCompteRenduULille.tex` | PASS (`exit=0`) | 31 198 o | PASS (`exit=0`) | 22 972 o |
| `doc/exPrezULille.tex` | PASS (`exit=0`) | 1 763 659 o | PASS (`exit=0`) | 1 761 894 o |

---

## Phase 2 — Couche LaTeX (`ulille-config.sty` + hooks)

- **Ajout** : `tex/ulille-config.sty` (`fontdir`, `logo`, `coverlogo`, `logoheight`, `fond`, `texte`, `structure`, `accent`, `surligneur`, `liens`, `coverfond`, `coverbloc`, `covertexte`, `mainfont`, `sansfont`, `linespread`).
- **Hooks ajoutés sans réécriture** sur `ulille-macros.sty`, `ulille-rapport.sty`, `ulille-lettre.sty`, `ulille-compte-rendu.sty`, `ulille-beamer.sty`.
- **Exemple & script de non-régression** : `doc/exStyleULille.tex`, `scripts/test-latex.sh`.

### Résultats `scripts/test-latex.sh`

| Document | LuaLaTeX (TeX Live 2026) | Taille PDF | Tectonic 0.17.0 | Taille PDF |
|---|---|---|---|---|
| `doc/exRapportULille.tex` | PASS (`exit=0`) | 41 805 o | PASS (`exit=0`) | 38 360 o |
| `doc/exLettreULille.tex` | PASS (`exit=0`) | 17 392 o | PASS (`exit=0`) | 15 855 o |
| `doc/exCompteRenduULille.tex` | PASS (`exit=0`) | 31 198 o | PASS (`exit=0`) | 22 969 o |
| `doc/exPrezULille.tex` | PASS (`exit=0`) | 1 763 659 o | PASS (`exit=0`) | 1 761 895 o |
| `doc/exStyleULille.tex` (`fontdir=fonts`) | PASS (`exit=0`) | 28 498 o | PASS (`exit=0`) | 25 653 o |

---

## Phase 3 — Core C (`ulille_core` + `ulille-gen` CLI + `ctest`)

- **Compilateur** : Homebrew Clang 23.1.5 (`-std=gnu2y -fdefer-ts`), zéro warning.
- **Dépendances** : `cilo` (`35763eb6ec78994f7327eb688e31eaa208d4dada` via FetchContent), `cJSON` v1.7.19 (MIT), `miniz` 3.1.2 (MIT).
- **Cibles construites** : `ulille_core`, `ulille-gen`, 5 suites `ctest` (`test_escape`, `test_state`, `test_generate`, `test_project_zip`, `test_platform`).

### Vérifications

- `ctest --test-dir app/build-core --output-on-failure` : **5/5 PASS (12,34 s)**, incluant export ZIP + extraction + recompilation Tectonic des 4 types (`rapport`, `lettre`, `compte-rendu`, `presentation`) en FR et EN.
- `ulille-gen --compile` : vérifié avec succès sur `rapport`, `lettre`, `compte-rendu`, `presentation` et `--zip`.

---

## Phase 4 — Interface native civue (SakaniUI + Lucide)

- **Cible** : `ulille-studio` liée à `civue::civue` (`87966d6ba2c7c38ffadea97876affb6bd4d8d681`) et `ulille_core`, zéro warning sous Clang 23.1.5.
- **Icônes** : 28 SVG locaux officiels Lucide `1.83.0` dans `app/assets/icons/` (licence ISC/MIT), intégrés via `civue_icons(... COLLECTIONS lucide=...)` sans appel réseau au build.
- **Design system (`app/src/ui/design.c`)** : tokens sémantiques traduits de SakaniUI avec la palette ULille (clair `#F7F5F2`/`#FFFFFF`/`#1E1E1E`, sombre `#000037`/`#0B0B4A`/`#FAF0E1`), typographie Marianne Bold enregistrée en face d'affichage, animations `cubic-bezier(0.22, 1, 0.36, 1)` (100/150/220/320 ms) respectant `ui->reduce_motion`.
- **Vérification visuelle** : mode headless `--snapshot-dir` vérifié sur les 4 étapes, le thème sombre et la barre latérale repliée.

---

## Phase 5 — Aperçu PDFium & jobs Tectonic asynchrones

- **PDFium** : release `chromium/8179` (`app/cmake/pdfium.cmake`), `libpdfium.dylib` (7,2 Mio) copiée à côté de `ulille-studio`, chargée dynamiquement par `ul_dlopen`/`ul_dlsym` (`app/src/preview/pdfium.c`).
- **Rendu & animations** : rendu BGRA sur worker thread, conversion en RGBA8 prémultiplié pour `civue_gfx_upload_image`, crossfade 320 ms sans flash blanc, réveil UI via `civue_window_wake`.
- **Compilation asynchrone** : `app/src/build/job.c` avec worker thread, debounce 450 ms, annulation de révisions obsolètes, repli vers LuaLaTeX si Tectonic absent.
- **Vérifications** :
  - `--build-test` : `done=1 frames=162 status=3 pages=4 tex=1 alloc=1 freed=0`, rendu PDF réel vérifié par capture.
  - `--build-error-test` : `ok=0 summary="! Undefined control sequence." log_len=937`, aucun crash.
  - `ULILLE_DISABLE_PDFIUM=1` : repli propre sans crash (`done=1`).

---

## Phase 6 — Export complet & persistance

- **Export UI (`app/src/ui/export_ui.c`)** :
  - Export ZIP (action primaire TopBar, compatible Overleaf) via `civue_file_panel_save` + `ul_project_export_zip`.
  - Export dossier LaTeX autonome (`ul_project_export_dir`).
  - Export PDF asynchrone sans blocage du thread UI (`pdf_export_worker` ou copie directe du PDF compilé à jour).
  - Copie du code `main.tex` dans le presse-papiers (`civue_clipboard_set_text`) et ouverture du dossier (`ul_open_folder`).
- **Persistance (`app/src/io/persist.c`)** : sauvegarde automatique debouncée (1 s) et restauration de `last-project.json` dans le dossier de données applicatif.
- **Vérifications** :
  - `ctest --test-dir app/build --output-on-failure` : 5/5 PASS (10,82 s).
  - `--export-test` : `tectonic=PASS`, `lualatex=PASS`, `persist=PASS`.
  - `--build-test` et `--build-error-test` : PASS.

---

## Phase 7 — Packaging & CI multi-plateforme

- **Scripts de packaging** :
  - `scripts/package-macos.sh` : bundle `ULille Studio.app` (avec `Info.plist`, `libpdfium.dylib`, `ulille-gen`, `assets/{tex,img,fonts,LICENSE}`) et archive ZIP via `ditto --norsrc`.
  - `scripts/package-windows.ps1` : staging Windows portable (`ulille-studio.exe`, `ulille-gen.exe`, `pdfium.dll`, DLL runtime MSYS2 CLANG64, `assets/`).
  - `scripts/package-linux.sh` : archive `.tar.gz` avec `libpdfium.so`, lanceur `ulille-studio.sh` et `assets/`.
- **Matrice GitHub Actions (`.github/workflows/ci.yml`)** :
  - Run vérifié vert sur `main` : <https://github.com/yannouuuu/univlille-studio/actions/runs/46192244982> (commit `344af8f`).
  - `macOS Apple Silicon` (`macos-15`, LLVM/Clang, `ctest`, CLI + headless `--snapshot-dir`/`--build-test`/`--build-error-test`/`--export-test`) : PASS (2m25s) -> `ULille-Studio-1.0.0-macos-arm64.zip` (11 Mio).
  - `Windows x64 (MSYS2 CLANG64)` (Clang 23.1.6, `ctest` 5/5, CLI + headless + packaging) : PASS (2m27s) -> `ULille-Studio-1.0.0-windows-x64.zip` (13 078 190 octets).
  - `Linux Wayland x64 (best-effort)` (Ubuntu 24.04 + Clang 22, `ctest`, CLI + `--snapshot-dir` + `--export-test`) : PASS (2m29s) -> `ULille-Studio-1.0.0-linux-x64.tar.gz` (12 Mio).

---

## Phase 8 — QA finale, documentation et release `v1.0.0`

- **Suite LaTeX (`bash scripts/test-latex.sh`)** : 10/10 PASS (`exRapportULille`, `exLettreULille`, `exCompteRenduULille`, `exPrezULille` sous LuaLaTeX & Tectonic, plus `exStyleULille`).
- **Tests CTest (`ctest --test-dir app/build --output-on-failure`)** : 5/5 PASS en 10,01 s (`test_escape`, `test_state`, `test_generate`, `test_project_zip` avec compilation Tectonic, `test_platform`).
- **Modes headless `ulille-studio`** :
  - `--snapshot-dir docs/screenshots` : 6 captures générées et inspectées (`step-document`, `step-style`, `step-content`, `step-export`, `dark-style`, `sidebar-collapsed`).
  - `--build-test` (`ULILLE_BUILD_SHOT=docs/screenshots/preview-real-pdf.png`) : `done=1 frames=139 status=3 pages=4 tex=1 alloc=1 freed=0`, aperçu PDFium réel vérifié visuellement.
  - `--build-error-test` : `ok=0 summary="! Undefined control sequence." log_len=937`.
  - `--export-test` : `tectonic=PASS`, `lualatex=PASS`, `persist=PASS`.
- **CLI `ulille-gen` & hygiène dépôt** :
  - Matrice `rapport`, `lettre`, `compte-rendu`, `presentation` × `fr`/`en` générée sans chemin absolu ; archive ZIP Overleaf vérifiée (`main.tex`, `img/`, `fonts/`, `tex/`, `Makefile`, `latexmkrc`, `LICENSES/`).
  - Audit propre : aucun `system()`, aucun chemin absolu codé en dur, tokens visuels centralisés dans `app/src/ui/design.c`, `PROMPT.md` conservé non suivi.
- **Documentation produite** : `README`, `LISEZMOI`, `THIRD_PARTY.md`, `app/README.md`, `docs/HANDOFF.md`, prête pour le tag `v1.0.0`.

---

## Refonte UI native par plateforme

- **Pont C99 partagé (`app/src/capi/ulille_capi.{h,c}`)** :
  - Ajout de `ulille_capi` (statique), `ulille_core_shared` (`ulille_core.dll` / `.dylib` / `.so`) et du test `test_capi` dans `app/CMakeLists.txt`.
  - Correction de la désérialisation JSON (`app/src/io/json.c`) pour les listes vides de chapitres/sections/diapositives.
  - Garde `__builtin_available(macOS 26.0, *)` + `ULILLE_HAS_SPAWN_ADDCHDIR` dans `app/src/platform/posix.c` pour compiler sans avertissement sur Xcode 16 (macOS 15 SDK) comme Xcode 27 (macOS 27 SDK).
- **macOS (`app/macos/Sources/ULilleStudioMac/`)** :
  - Interface native SwiftUI **Liquid Glass** (`.glassEffect()`, `GlassEffectContainer`, `.buttonStyle(.glass)` / `.glassProminent`, sidebar flottante, `PDFKit.PDFView` avec capsule HUD flottante), script `scripts/build-macos-swift.sh` et `scripts/package-macos.sh`.
  - Captures vérifiées dans `docs/screenshots/macos/` (`macos-document-pdf.png`, `macos-style.png`, `macos-content.png`, `macos-export.png`, `macos-dark-style.png`) après audit visuel et correction du contraste HUD / sidebar.
- **Linux (`app/src/ui/`)** :
  - Refonte **ShadCN UI** sur `civue` inspirée de `quarrel/quarrel` : cadre `#171717` / `#F5F5F5` + panneau principal arrondi `#0A0A0A` / `#FFFFFF`, breadcrumb + badge sans point médian, boutons `36 px` `rounded(lg)`, switches `32×18 px`.
  - Vérifications headless : `ctest` 6/6 PASS (15,14 s), captures `docs/screenshots/linux-shadcn/*.png`, `--build-test`, `--build-error-test`, `--export-test` PASS.
- **Windows (`app/windows/ULilleStudio.WinUI/`)** :
  - Application native **WinUI 3** (.NET 8 + Windows App SDK 1.7, `MicaBackdrop`, `ColorPicker`, `Windows.Data.Pdf.PdfDocument`, P/Invoke `ulille_core.dll`) et `scripts/package-windows.ps1`.
- **CI GitHub Actions multi-plateforme vérifiée verte** :
  - Run complet : <https://github.com/yannouuuu/univlille-studio/actions/runs/46199949004> (commit `78a36c2`).
  - `Windows x64 (MSYS2 CLANG64)` : PASS (3m54s, `ulille_core.dll` + `ctest` 6/6 + `dotnet publish` WinUI 3 + packaging).
  - `macOS Apple Silicon` : PASS (2m41s, `ctest` 6/6 + SwiftUI Liquid Glass + `--capture-demo` + packaging).
  - `Linux Wayland x64 (best-effort)` : PASS (2m50s, ShadCN `civue` + `ctest` 6/6 + headless checks + packaging).








