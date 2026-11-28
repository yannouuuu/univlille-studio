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


