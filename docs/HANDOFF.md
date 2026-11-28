# ULille Studio — Handoff Mainteneur (`v1.0.0`)

Document de passation technique pour la maintenance et l'évolution d'ULille Studio.

---

## 1. Vue d'ensemble du dépôt

```text
tex/                  Styles LaTeX historiques (Pierre Boulet) + ulille-config.sty
img/, fonts/          Logos PDF vectoriels, fonds Beamer, polices Marianne & Spectral
doc/                  Exemples historiques + doc/exStyleULille.tex
docs/
  screenshots/        Captures headless de référence (UI + aperçu PDFium réel)
  build-log.md        Journal chronologique des phases 1 à 8
  HANDOFF.md          Ce document
scripts/
  test-latex.sh       Suite de non-régression LuaLaTeX + Tectonic (10 compilations)
  package-*.sh/.ps1   Packaging macOS arm64, Windows x64, Linux x64
app/
  CMakeLists.txt      FetchContent cilo + civue, ulille_core, ulille-gen, ulille-studio
  cmake/pdfium.cmake  Téléchargement/cache PDFium chromium/8179 + copie post-build
  third_party/        cJSON v1.7.19 (MIT) & miniz 3.1.2 (MIT)
  assets/icons/       28 SVG officiels Lucide 1.83.0 + LICENSE
  src/platform/       Abstraction OS (POSIX spawn/dlopen/pthreads, Win32 CreateProcessW)
  src/io/             Chemins, JSON cJSON, logs, persistance auto last-project.json
  src/latex/          Échappement LaTeX, générateur 4 gabarits, copie assets, projet
  src/export/         Export ZIP Overleaf (miniz)
  src/build/          Détection Tectonic/LuaLaTeX + worker thread asynchrone (450 ms)
  src/preview/        Chargeur dynamique PDFium + conversion BGRA->RGBA8 prémultiplié
  src/ui/             Design system SakaniUI/ULille, composants, 4 étapes, aperçu, snapshot
  tests/              5 exécutables CTest (ulille_core + compilation Tectonic réelle)
```

---

## 2. Décisions d'architecture clés

1. **Rétrocompatibilité LaTeX stricte** :
   - `tex/ulille-config.sty` fournit une couche `kvoptions` (`fond`, `texte`, `structure`, `accent`, `surligneur`, `liens`, `coverfond`, `coverbloc`, `covertexte`, `fontdir`, `logo`, `coverlogo`, `logoheight`, `mainfont`, `sansfont`, `linespread`).
   - Si `ulille-config` n'est pas chargé, les 4 styles historiques produisent un résultat identique au dépôt amont.
   - `ulille-config.sty` diffère l'application des couleurs au chargement de `xcolor` (`\AtEndPreamble` / `\AfterPackage`) pour éviter les conflits d'options.
2. **Projets exportés 100 % autonomes** :
   - Aucun chemin absolu (`/Users/...`, `C:\...`) dans `main.tex` : `\graphicspath{{img/}}`, `fontdir=fonts`, `tex/` embarqués.
   - Archive ZIP compatible Overleaf (inclut `latexmkrc` et `Makefile`).
3. **Compilation LaTeX sécurisée et non bloquante** :
   - Aucun appel à `system()` ; exécution via `posix_spawn` (avec `posix_spawn_file_actions_addchdir` si disponible) ou `CreateProcessW` avec timeout et annulation.
   - Sur macOS, `/Library/TeX/texbin/lualatex` (TeX Live) est prioritaire sur `/usr/local/bin/lualatex` (reliquat MiKTeX sans `.fmt`).
4. **PDFium chargé dynamiquement sans dépendance de link dur** :
   - Chargement par `dlopen` / `LoadLibrary` (`app/src/preview/pdfium.c`). Si la bibliothèque partagée est absente ou désactivée (`ULILLE_DISABLE_PDFIUM=1`), l'UI bascule proprement sur l'aperçu synthétique de gabarit.
5. **UI native C2y sans WebView ni serveur HTTP** :
   - Tokens SakaniUI traduits dans `app/src/ui/design.c` avec palette ULille, police d'affichage Marianne Bold et animations `cubic-bezier(0.22, 1, 0.36, 1)` respectant `ui->reduce_motion`.

---

## 3. Points d'attention & limites connues

- **Licence `civue` / `cilo`** : les dépôts amont n'ont pas de fichier `LICENSE` (documenté dans `THIRD_PARTY.md` et les notes de release). Ne pas les vendorer tant que leur licence amont n'est pas clarifiée.
- **Linux Wayland** : validé en compilation + CTest + rendu headless (`ubuntu-24.04` CI, `continue-on-error: true`), classé *best-effort* faute d'environnement Wayland interactif en CI.
- **Signature / notarisation** : les archives CI macOS et Windows ne sont pas signées/notarisées (Gatekeeper/SmartScreen peuvent demander confirmation à l'ouverture).
- **Éditeur LaTeX brut** : la v1.0.0 privilégie un parcours structuré en 4 étapes + copie/export du code généré ; aucun éditeur texte LaTeX arbitraire n'est embarqué.

---

## 4. Flux CI & Release

- Workflow [`.github/workflows/ci.yml`](../.github/workflows/ci.yml) :
  - Se déclenche sur `push` (`main` et tags `v*`) et `pull_request`.
  - Construit et teste macOS arm64 (`macos-15`), Windows x64 (`MSYS2 CLANG64`), et Linux x64 (`ubuntu-24.04` + Clang 22).
  - Sur tag `v*` (si `macos` et `windows` réussissent), publie la GitHub Release avec les trois archives attachées et l'avertissement de licence.
- **Attention** : ne jamais pousser vers le remote `upstream` (`gitlab.univ-lille.fr`) ; toujours cibler `origin` (`github.com/yannouuuu/univlille-studio`).

---

## 5. Pistes d'évolution (v1.1+)

1. Prise en charge de plusieurs établissements (plug-in de presets JSON externes dans l'onglet Document).
2. Signature Apple Developer + notarisation macOS et certificat Authenticode Windows.
3. Cache de pré-téléchargement des paquets Tectonic ou détection guidée dans l'interface si aucun compilateur LaTeX n'est installé.
4. Import inverse d'un fichier `project.json` depuis l'interface graphique (actuellement géré par `ulille-gen --config` et la restauration auto `last-project.json`).
