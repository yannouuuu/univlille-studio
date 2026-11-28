# Third-Party Components & Licenses

ULille Studio (`app/` and `tex/ulille-config.sty`) builds upon the original Université de Lille LaTeX styles (GPLv3) and the third-party libraries/assets listed below.

> **Disclaimer**: Unofficial tool, not affiliated with Université de Lille (*outil non officiel, non affilié à l'Université de Lille*).

## Important Notice Regarding `civue` and `cilo`

The desktop UI (`ulille-studio`) and core container utilities (`ulille_core`) depend via CMake `FetchContent` on two upstream C libraries:
- **`civue`** (`87966d6ba2c7c38ffadea97876affb6bd4d8d681`) — <https://code.vexcited.com/ciko/civue.git>
- **`cilo`** (`35763eb6ec78994f7327eb688e31eaa208d4dada`) — <https://code.vexcited.com/ciko/cilo.git>

**As of release `v1.0.0`, neither the `civue` nor the `cilo` upstream repository contains a `LICENSE` file or explicit license notice (*aucune licence explicite en amont*).**
Consequently:
- Neither library is vendored inside the Git repository source tree (both are fetched at configure time via CMake `FetchContent` pinned to the commits above).
- Pre-built release archives attached to GitHub Releases link these upstream commits for convenience; verify upstream licensing with the `civue`/`cilo` author before any commercial or extended redistribution.

---

## Complete Dependency Matrix

| Component | Version / Pinned Ref | Role in ULille Studio | Integration | Upstream / Source | License |
| --- | --- | --- | --- | --- | --- |
| **ulille-latex** | `1ac37d8212975db71e6f4cb8a29cb47e03a6057a` (Pierre Boulet) | Official ULille LaTeX styles (`tex/`, `img/`, `fonts/`, `doc/`) | Base repository history | <https://gitlab.univ-lille.fr/pierre.boulet/ulille-latex> | **GPL-3.0** (`LICENSE`) |
| **civue** | `87966d6ba2c7c38ffadea97876affb6bd4d8d681` | Native GPU-accelerated C2y UI toolkit | CMake `FetchContent` | <https://code.vexcited.com/ciko/civue.git> | **No explicit upstream license** |
| **cilo** | `35763eb6ec78994f7327eb688e31eaa208d4dada` | C2y arena/container primitives | CMake `FetchContent` | <https://code.vexcited.com/ciko/cilo.git> | **No explicit upstream license** |
| **cJSON** | `v1.7.19` (`sha256: 7fa616e3046edfa7a28a32d5f9eacfd23f92900fe1f8ccd988c1662f30454562`) | Project JSON serialization & theme presets | Vendored in [`app/third_party/cjson/`](app/third_party/cjson/) | <https://github.com/DaveGamble/cJSON> | **MIT** ([`LICENSE`](app/third_party/cjson/LICENSE)) |
| **miniz** | `3.1.2` (`sha256: f0446d863f9c19926ad9483c523fdc42e42b8d4a6a431d27e09d49c79a140d9a`) | Overleaf-compatible ZIP archive export & PNG snapshot encoding | Vendored in [`app/third_party/miniz/`](app/third_party/miniz/) | <https://github.com/richgel999/miniz> | **MIT** ([`LICENSE`](app/third_party/miniz/LICENSE)) |
| **Lucide Icons** | `1.83.0` | 28 UI SVG icons compiled into Linux `ulille-studio` via `civue_icons` | Local SVGs in [`app/assets/icons/`](app/assets/icons/) | <https://lucide.dev> | **ISC / MIT** ([`LICENSE`](app/assets/icons/LICENSE)) |
| **PDFium** | `chromium/8179` (`pdfium-binaries`) | PDF preview rasterization on Linux (`dlopen`, `libpdfium.so`) | Downloaded/cached at configure (`app/cmake/pdfium.cmake`) | <https://github.com/bblanchon/pdfium-binaries> | **Apache-2.0 / BSD-3-Clause** |
| **Windows App SDK (WinUI 3)** | `1.7.*` + .NET 8 | Native Windows UI (`MicaBackdrop`, Fluent 2, `Windows.Data.Pdf`) | NuGet restore (`app/windows/ULilleStudio.WinUI/`) | <https://github.com/microsoft/WindowsAppSDK> | **MIT** |
| **Apple SwiftUI & PDFKit** | macOS SDK | Native macOS Liquid Glass UI (`macOS 26+` / `.regularMaterial` fallback) | System frameworks (`SwiftUI`, `AppKit`, `PDFKit`) | Apple Inc. | System SDK |
| **Tectonic** | `0.17.0` | Recommended sandboxed XeTeX/LaTeX compiler engine | External runtime CLI (`PATH`) | <https://tectonic-typesetting.github.io/> | **MIT** |
| **Spectral** | Bundled upstream in `fonts/` | Primary serif body & heading font | Repo assets (`fonts/`) | Google Fonts / Production Type | **SIL Open Font License 1.1** |
| **Marianne** | Bundled upstream in `fonts/` | Official sans-serif UI & document display font | Repo assets (`fonts/`) | État français / Système de Design de l'État | **Marque d'État / Charte graphique de l'État** |

---

## Notice for Generated LaTeX Projects

Every project exported by ULille Studio (`ulille-gen` or the GUI export) includes:
- `fonts/` (Spectral & Marianne subsets needed for compilation)
- `img/` (Université de Lille logos and Beamer backgrounds from `ulille-latex`)
- `tex/` (`ulille-*.sty` under GPL-3.0)
- `LICENSES/` (project `LICENSE` + third-party attribution summary)
