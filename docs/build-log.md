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
