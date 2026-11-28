# ULille Studio (`app/`)

Application desktop à interfaces natives par plateforme, alimentée par un cœur partagé en **C2y** (`ulille_core` / pont C99 `ulille_capi`), pour concevoir, personnaliser, prévisualiser et exporter des documents LaTeX conformes à l'identité visuelle de l'Université de Lille (*rapport*, *lettre*, *compte-rendu*, *présentation Beamer*).

> **Avertissement** : Outil non officiel, non affilié à l'Université de Lille. Basé sur les styles LaTeX de Pierre Boulet (GPL v3). Voir [`THIRD_PARTY.md`](../THIRD_PARTY.md) pour les dépendances tierces (notamment l'absence de licence explicite sur `civue` et `cilo`).

---

## Captures d'écran des interfaces natives

| macOS — SwiftUI Liquid Glass (clair + PDFKit) | macOS — SwiftUI Liquid Glass (sombre) |
| --- | --- |
| ![macOS Liquid Glass clair](../docs/screenshots/macos/macos-document-pdf.png) | ![macOS Liquid Glass sombre](../docs/screenshots/macos/macos-dark-style.png) |

| Linux — ShadCN UI sur `civue` (clair + PDFium) | Linux — ShadCN UI sur `civue` (sombre) |
| --- | --- |
| ![Linux ShadCN clair](../docs/screenshots/linux-shadcn/preview-real-pdf.png) | ![Linux ShadCN sombre](../docs/screenshots/linux-shadcn/dark-style.png) |

---

## Architecture par plateforme

- **Cœur partagé C2y (`ulille_core` + pont C99 `ulille_capi`)** :
  - `src/state.c`, `src/theme.c`, `src/studio.c` : modèle projet unifié, presets (*Institutionnel*, *Sobre*, *Contrasté*, *Personnalisé*), validation.
  - `src/latex/{escape,generate,assets,project}.c` : échappement LaTeX UTF-8 complet, génération des 4 gabarits FR/EN, projets autonomes sans chemin absolu.
  - `src/export/zip.c` : archive ZIP compatible Overleaf (`main.tex`, `Makefile`, `latexmkrc`, `LICENSES/`).
  - `src/build/tectonic.c` : détection Tectonic / LuaLaTeX, exécution sécurisée (`posix_spawn` / `CreateProcessW`).
  - `src/capi/ulille_capi.{h,c}` : API C99 plate (`libulille_capi.a` / `ulille_core.dll`) sans dépendance C2y dans le header.
- **macOS (`app/macos/Sources/ULilleStudioMac/`)** : application native **SwiftUI Liquid Glass** (`GlassEffectContainer`, `.glassEffect()`, `.buttonStyle(.glass)` / `.glassProminent`, barre flottante translucide, `PDFKit.PDFView`, `ColorPicker`, `Form` `.formStyle(.grouped)`), reliée à `libulille_capi.a`.
- **Windows (`app/windows/ULilleStudio.WinUI/`)** : application native **WinUI 3** (.NET 8 + Windows App SDK 1.7, `MicaBackdrop`, barre de titre étendue, `NavigationView`, `ColorPicker`, `Windows.Data.Pdf.PdfDocument`, P/Invoke sur `ulille_core.dll`).
- **Linux (`app/src/ui/`, `ulille-studio`)** : interface **ShadCN UI** (palette Neutral `#171717` / `#0A0A0A` sombre et `#F5F5F5` / `#FFFFFF` claire, cadre + panneau principal arrondi, boutons `36 px`, switches `32×18 px`, icônes Lucide et aperçu **PDFium**).
- **`ulille-gen`** (`src/cli_main.c`) : utilitaire CLI headless multiplateforme.

---

## Compiler et tester

### macOS (Apple Silicon — SwiftUI Liquid Glass)

```bash
brew install llvm cmake ninja tectonic
bash scripts/build-macos-swift.sh app/build-swift
ctest --test-dir app/build-swift --output-on-failure
open "app/build-swift/ULille Studio.app"
```

### Windows 10/11 x64 (MSYS2 CLANG64 + .NET 8 WinUI 3)

1. Dans **MSYS2 CLANG64** :
   ```bash
   cmake -S app -B app/build-win -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DULILLE_BUILD_STUDIO=OFF -DULILLE_BUILD_TESTS=ON
   cmake --build app/build-win
   ctest --test-dir app/build-win --output-on-failure
   ```
2. Dans **PowerShell** :
   ```powershell
   dotnet publish app\windows\ULilleStudio.WinUI\ULilleStudio.WinUI.csproj -c Release -r win-x64 -p:Platform=x64 --self-contained true
   .\scripts\package-windows.ps1 -BuildDir app\build-win -OutDir app\out -Version 1.0.0
   ```

### Linux Wayland x64 (ShadCN `civue`)

```bash
cmake -S app -B app/build-linux -G Ninja -DCMAKE_C_COMPILER=clang-22 -DCMAKE_BUILD_TYPE=Release -DULILLE_BUILD_STUDIO=ON
cmake --build app/build-linux
ctest --test-dir app/build-linux --output-on-failure
./app/build-linux/ulille-studio --assets "$PWD"
```

### Suite LaTeX de non-régression

```bash
bash scripts/test-latex.sh
```
