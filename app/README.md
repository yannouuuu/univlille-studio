# ULille Studio (`app/`)

Application desktop native en **C2y** (`-std=gnu2y -fdefer-ts`) et utilitaire CLI pour concevoir, personnaliser, prévisualiser et exporter des documents LaTeX conformes à l'identité visuelle de l'Université de Lille (*rapport*, *lettre*, *compte-rendu*, *présentation Beamer*).

> **Avertissement** : Outil non officiel, non affilié à l'Université de Lille. Basé sur les styles LaTeX de Pierre Boulet (GPL v3). Voir [`THIRD_PARTY.md`](../THIRD_PARTY.md) pour les dépendances tierces (notamment l'absence de licence explicite sur `civue` et `cilo`).

---

## Captures d'écran

| Parcours Document & Aperçu PDFium réel | Parcours Style (mode sombre) |
| --- | --- |
| ![Document + aperçu PDFium réel](../docs/screenshots/preview-real-pdf.png) | ![Style mode sombre](../docs/screenshots/dark-style.png) |

| Parcours Contenu (Compte-rendu) | Parcours Export |
| --- | --- |
| ![Contenu compte-rendu](../docs/screenshots/step-content.png) | ![Export](../docs/screenshots/step-export.png) |

---

## Architecture

- **`ulille_core`** (bibliothèque statique sans UI) :
  - `src/state.c`, `src/theme.c`, `src/studio.c` : modèle projet unifié, presets (*Institutionnel*, *Sobre*, *Contrasté*, *Personnalisé*), validation et génération de nom de projet.
  - `src/latex/{escape,generate,assets,project}.c` : échappement LaTeX UTF-8 complet, génération des 4 types de documents en français et anglais, copie des assets (`tex/`, `img/`, `fonts/`) sans aucun chemin absolu.
  - `src/export/zip.c` : export d'archive ZIP compatible Overleaf (`main.tex`, `Makefile`, `latexmkrc`, `README.md`, `LICENSES/`).
  - `src/build/tectonic.c` : détection Tectonic (prioritaire) et LuaLaTeX, exécution sécurisée sans `system()` (`posix_spawn` / `CreateProcessW`), extraction d'erreurs.
  - `src/io/{paths,json,log,persist}.c` : chemins portables, sérialisation cJSON, journalisation et sauvegarde/restauration automatique (`last-project.json`).
- **`ulille-gen`** (`src/cli_main.c`) : générateur CLI headless sans dépendance graphique.
- **`ulille-studio`** (`src/main.c`, `src/ui/*`, `src/preview/pdfium.c`, `src/build/job.c`) : interface native GPU via `civue`, tokens SakaniUI + palette ULille, 28 icônes Lucide compilées, compilation asynchrone debouncée (450 ms) et rendu temps réel PDFium (`chromium/8179`).

---

## Prérequis

- **Compilateur C2y avec `-fdefer-ts`** : Clang 22 ou supérieur (testé avec Clang 23.1.5 sur macOS, Clang 23.1.6 sur Windows MSYS2 CLANG64, Clang 22 sur Ubuntu 24.04).
- **CMake >= 3.29** et **Ninja**.
- **Moteur LaTeX à l'exécution** :
  - **Tectonic 0.17+** recommandé (sans installation TeX Live requise) ;
  - ou **LuaLaTeX** (TeX Live 2024/2026 ; sur macOS `/Library/TeX/texbin/lualatex` est prioritaire).

---

## Compiler et tester

### macOS (Apple Silicon — référence)

```bash
brew install llvm cmake ninja tectonic
CC=/opt/homebrew/opt/llvm/bin/clang \
cmake -S app -B app/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build app/build
ctest --test-dir app/build --output-on-failure
```

Lancer l'application :

```bash
./app/build/ulille-studio --assets "$PWD"
```

### Windows 10/11 x64 (MSYS2 CLANG64)

Dans un shell **MSYS2 CLANG64** :

```bash
pacman -S --needed \
  mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake \
  mingw-w64-clang-x86_64-ninja mingw-w64-clang-x86_64-webview2-loader \
  mingw-w64-clang-x86_64-libwebp mingw-w64-clang-x86_64-winpthreads \
  mingw-w64-clang-x86_64-pkgconf
cmake -S app -B app/build-win -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
cmake --build app/build-win
ctest --test-dir app/build-win --output-on-failure
```

### Linux Wayland x64 (best-effort)

```bash
# Ubuntu 24.04 : clang-22, cmake, ninja-build, glslc, libvulkan-dev,
# libwayland-dev, libxkbcommon-dev, libfreetype-dev, libharfbuzz-dev,
# libfontconfig-dev, libfribidi-dev, librsvg2-dev, libcairo2-dev, ...
cmake -S app -B app/build-linux -G Ninja -DCMAKE_C_COMPILER=clang-22 -DCMAKE_BUILD_TYPE=Release
cmake --build app/build-linux
ctest --test-dir app/build-linux --output-on-failure
```

### Suite LaTeX de non-régression

```bash
bash scripts/test-latex.sh
```

---

## Utilisation CLI (`ulille-gen`) et modes headless

```bash
# Générer un rapport prêt à compiler et produire le PDF via Tectonic
./app/build/ulille-gen --type rapport --preset institutionnel --lang fr --out /tmp/mon-rapport --compile

# Exporter une archive ZIP prête pour Overleaf
./app/build/ulille-gen --type presentation --beamer-theme institutionnelFonce --zip /tmp/slides-ulille.zip

# Modes de vérification headless de ulille-studio
./app/build/ulille-studio --snapshot-dir docs/screenshots --assets "$PWD"
./app/build/ulille-studio --build-test --assets "$PWD"
./app/build/ulille-studio --build-error-test --assets "$PWD"
./app/build/ulille-studio --export-test --assets "$PWD"
```

---

## Packaging de distribution

```bash
# macOS (.app + .zip)
bash scripts/package-macos.sh app/build app/out 1.0.0

# Linux (.tar.gz)
bash scripts/package-linux.sh app/build-linux app/out 1.0.0
```

Sous Windows (PowerShell) :

```powershell
.\scripts\package-windows.ps1 -BuildDir app\build-win -OutDir app\out -Version 1.0.0
```
