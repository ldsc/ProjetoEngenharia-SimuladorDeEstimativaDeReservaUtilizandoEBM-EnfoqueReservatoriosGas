# CONVENCOES.md

Convenções e decisões de arquitetura do projeto. Ler antes de qualquer mudança.

## Project

BDLGQF (Oil Alchemy Analyzer, public-facing name "GeoForense") —
Qt6/C++ desktop app for the Laboratório de Geoquímica Forense at LENEP/UENF.
Manages oil sample records: physical/geological properties, geochemical
profile (compounds/biomarkers from FID and MS chromatograms), comparison,
statistics, manual classification, geographic origin map, and reporting.
Full design rationale, now in LyX/LaTeX (migrated from `.docx`, ago/2026 —
see "Reading the docs" below), two separate documents:
`4-Execucao-Detalhamento-Construcao-Versao-1/doc/ManualDoDesenvolvedor/DocumentoMestre-GeoForense.lyx`
(Chapters 1-7: technical/academic — specification, OO analysis, design,
source code, tests) and
`4-Execucao-Detalhamento-Construcao-Versao-1/doc/ManualDoUsuario/ManualDoUsuario-GeoForense.lyx`
(end-user manual, screenshots). Build order and open decisions:
`6-Gestao/BDLGQF_Planejamento.md`.

## Reading the docs

The monografia is LyX (`.lyx`), not `.docx` — it's plain text (LyX's own
lightweight markup, not raw LaTeX), so just `Read` it directly, no
extraction step needed. For structural lookups (class attributes, method
signatures, use cases, relationships), still prefer the `.puml` sources in
`4-Execucao-Detalhamento-Construcao-Versao-1/uml/` — same information, even
faster to scan. `classes.puml` is the one you'll want most often when
implementing a class. Open the `.lyx` chapters when you need prose
(rationale, justification, domain explanation), not structure.

Chapter 6 (Código-Fonte) does **not** paste code as text — each class is a
`\lstinputlisting{../../src/...}` pointing at the real file in the repo
(`listings` LaTeX package), so the listing is always current with zero
duplication. Follow that pattern for any new class added to that chapter;
never paste a code excerpt into the `.lyx` source directly.

LaTeX toolchain (`texlive-latex-base texlive-lang-portuguese
texlive-latex-extra texlive-fonts-recommended texlive-publishers lyx`, via
apt) is installed on the dev machine. Compile via LyX (`lyx -f all -e pdf2
arquivo.lyx`, or Ctrl+R / File→Export→PDF in the GUI) on the **master**
file of each document — not plain `pdflatex` directly, and not on a child
chapter file (it needs the LyX→LaTeX conversion step, and the master's
preamble — the `\lstset{literate=...}` UTF-8 table for `\lstinputlisting`
lives only there, not in each chapter's own `\begin_preamble`). After
`lyx -f all -e latex arquivo.lyx`, a plain `pdflatex arquivo.tex` run twice
more settles cross-references/TOC with no more warnings. **Always pass
`-f all`**: run non-interactively, `lyx -e latex` answers its own "overwrite
existing `Cap*.tex`?" prompt with *keep* (only a `Assuming answer is
&Manter arquivo` line in the output), so `pdflatex` silently compiles stale
chapters — that's how the C2 commit (42f8729) shipped a PDF without its new
Chapter 4 text. When checking a regenerated PDF, grep `pdftotext` output for
a sentence of the new *prose*, not a method name — Chapter 6 pulls in the
real source via `\lstinputlisting`, so identifiers show up in the PDF even
when the prose is stale. Both PDFs (Manual do
Desenvolvedor, Manual do Usuário) are committed alongside their `.lyx`
sources — the `.pdf` is the deliverable; intermediate `.tex`/`.aux`/`.log`/
`.eps` build byproducts are gitignored, regenerate them locally instead of
looking for them in the repo.

## Session protocol

Before starting work, read `6-Gestao/BDLGQF_Planejamento.md` to see which
checkboxes are already marked — that tells you the current phase and what's
next. Work on the next unchecked item unless told otherwise. After finishing
a task **and confirming it compiles**, check its box in that file as part of
the same commit. Don't
jump ahead to a later phase's items while earlier ones are still unchecked,
unless explicitly asked to.

## Commands

```bash
# Configure + build (Linux/macOS)
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . -j$(nproc)

# Run tests
ctest --output-on-failure

# Run the app
./build/bdlgqf-build/BDLGQF
```

**Never mark a task done without running the build command above and confirming
it compiles clean.** This project's #1 past failure mode was code written and
reviewed but never actually compiled until much later. Build after every class,
not just at the end of a session.

## Project structure

```
src/core/    # Domain models + business services (Oil, OilService,
             # ComparisonService, StatisticsService, ClassificationService,
             # ExportService, GeochemistryService)
src/data/    # Persistence (DatabaseManager, OilRepository,
             # GeochemistryRepository)
src/ui/      # MainWindow, managers (StyleManager, ThemeManager), widgets,
             # dialogs, components
src/utils/   # Shared utilities
```

## Conventions

- One class per file pair (.h/.cpp). Keep files under ~150 lines — if a class
  is growing past that, it's a signal to split responsibilities, not to keep
  going. (Exception: pure data classes with many getters/setters, e.g. `Oil`.)
- Naming: `PascalCase` classes, `camelCase` methods, `m_` prefix for private
  members, `on` prefix for slots, `k` prefix for constants.
- UI layer never touches `DatabaseManager` or SQL directly — always through a
  Service.
- Every new UI-facing string goes through `tr()`, even while the app stays
  Portuguese-only — costs nothing now, avoids a retrofit sweep later for
  Fase 11 (Internationalization, `6-Gestao/BDLGQF_Planejamento.md`).
- Follow the class dictionary in the monografia (Chapter 4,
  `Cap4-AnaliseOrientadaAObjeto.lyx`) for attribute and method names exactly,
  unless we explicitly agree to change it — then update the doc (and
  `uml/classes.puml`) in the same commit. A new signal counts as a method
  change for this rule — see `OilService::oilsChanged()` in both files for
  the pattern (`+methodName()  {signal}` in the `.puml`).

## Architecture decisions already made (do not relitigate without asking)

- Classification is **manual**, by the user. `ClassificationService` only
  *suggests* a category (from API gravity); it does not auto-classify. No ML.
- No cloud sync. Sharing between labs happens via exporting/importing the
  whole SQLite `.db` file. The `.db` must stay self-contained.
- Chromatogram images (FID/MS) are stored as **BLOB inside SQLite**, never as
  external file paths — required for the `.db` to stay portable.
- Geochemical compound names are **free text**, not a fixed enum — weathering
  means different oils have different compounds present. `source` field
  distinguishes "FID" vs "MS".
- Ratios (e.g. Pr/Ph) are calculated automatically from stored compound areas,
  but user-editable (`isManual` flag on `OilRatio`).
- Map is hybrid: `MapView` interface with `StaticMapView` (offline, default,
  QPainter over static image) and `WebMapView` (online, QtWebEngine,
  optional). Choice made at runtime based on connectivity. Do not drop the
  offline path.
- Schema migrations matter from v2 onward (post-launch) — `DatabaseManager`
  needs versioning + `ALTER TABLE`, not just `CREATE TABLE IF NOT EXISTS`.
- Deleting an `Oil` must cascade-delete its `CompoundMeasurement` and
  `OilRatio` rows (`ON DELETE CASCADE` or explicit repository cleanup).
- `OilService` caches `Oil` objects — use `std::shared_ptr<Oil>`, not raw
  pointers, so UI references stay valid across a cache refresh.
- Parsing user-entered compound areas must handle Brazilian decimal comma
  ("12450,5"), not just dot.
- Target platforms: Linux and Windows. Windows is built on a native
  `windows-latest` GitHub Actions runner — never cross-compiled from Linux.
- The default `.db` lives at `QStandardPaths::AppDataLocation` (set up in
  `main.cpp` before `MainWindow` is constructed). Export/Import (Fase 7)
  stay explicit copies to/from a path the user picks — they don't change
  where the default database lives.
- Standard deviation is always **population** (divide by N, not N-1)
  everywhere in the project — decided in `StatisticsService`, to avoid a
  division-by-zero/undefined result when N=1. `CorrelationService` (Fase 5)
  must follow the same convention when calculating RSD (relative standard
  deviation).
- `OilService` is a `QObject` and emits `oilsChanged()` at the end of every
  successful `addOil()`/`updateOil()`/`deleteOil()` — `MainWindow` connects
  it straight to `refreshAllTabs()` (`MainWindowRefresh.cpp`), so every tab
  with a `refresh()` self-updates on any oil mutation from any tab, not just
  on a database switch/merge. Because of this, the 5 tabs without a manual
  refresh button (Comparar, Classificação, Perfil Geoquímico, Relatórios,
  Análise Multivariada) still stay in sync — and the 4 that used to have one
  (Biblioteca, Mapa, Estatísticas, Dashboard) had it **removed** as
  redundant (ago/2026). Don't re-add a manual refresh button for plain
  data-staleness — wire the new/changed data path through `OilService`
  instead. `MergeService` is the one deliberate exception (writes oils
  directly via SQL, bypassing `OilService`) — `MainWindow::onMergeDatabase()`
  calls `refreshAllTabs()` explicitly after a successful merge.
- First run (no `--database`, no `DatabaseManager::lastUsedPath()` yet, or
  its file vanished): `main.cpp` shows `FirstRunDialog` (Inkscape-style —
  create/open/use default) before the splash, unless
  `DatabaseManager::skipFirstRunDialog()` is set. Whatever gets resolved
  there becomes the new `lastUsedPath()` — don't add a second "pick a
  database" prompt anywhere else; extend this one.
- `ComparisonWidget` ("Comparar" tab) compares **N** samples (checkbox list
  + side-by-side table), not a fixed pair — the old 2-combobox limit was
  Fase 3's stated minimum scope, not a permanent decision. The pairwise
  similarity score/bar chart (`ComparisonService::compareOils()`) are kept
  as a bonus only when exactly 2 are checked; they don't generalize to N
  (see rationale in `ComparisonWidget.h`) — don't try to stretch them to
  N without a fresh domain decision. For true N-sample analysis
  (clustering/variance), that's "Análise Multivariada" (PCA/dendrogram),
  not this tab.
- `QApplication::setOrganizationName("LENEP-UENF")` /
  `setApplicationName("BDLGQF")` are set at the top of `main()`, before
  anything touches `QSettings` — don't remove or change these without
  updating every existing user's saved preferences path
  (`~/.config/LENEP-UENF/BDLGQF.conf` on Linux) in the same breath.
- Integração automática dos perfis (Fase 14, out/2026) é **porte fiel** dos
  scripts do artigo do MPB e foi validada contra eles pico a pico. Não
  "melhorar" o algoritmo sem refazer essa comparação: a tentativa de dar
  "segunda chance" a pico deslocado recuperou 13 valores mas criou 49 onde o
  artigo tem n.d. (inclusive esteranos C27 do Grupo B) - revertida. O
  aprendizado de posição pela integração manual do Igor e a reintegração
  pontual do B02PIAC1023 ficaram fora de propósito (específicos do conjunto
  do artigo); valor de traço vira n.d. (regra do artigo de 29/09/2026). O
  teste de assinatura de isoprenoide (Pr/Ph no m/z 183) nunca rodou no
  script do artigo (numpy.bool_ comparado com `is False`): aqui vira só
  aviso, para os números baterem.
- Ano da análise sai do nome do arquivo (`...AB5925.D` = 2025), não do
  relógio do equipamento - o do LabGeo está atrasado (injeções de 2025-2026
  gravadas como 2012-2014). `acquired_at` fica só como registro.
- Grupos de amostras (`sample_groups`) são a unidade de seleção e cor de
  todas as figuras; grupo de referência = preto/tracejado, como no artigo.
- Fotos são reduzidas a 1600 px/JPEG 85 ao entrar no banco (as originais
  da câmera incharam um banco de teste para 116 MB).

## Build order

See `6-Gestao/BDLGQF_Planejamento.md` for the full phase-by-phase plan with a
checkbox per class/task — check it first, every session (see "Session
protocol" above). Short version: domain core (`Oil`/`OilRepository`/
`OilService`) → minimal working UI slice → analysis services → export →
geochemistry profile → map → packaging. Map is last on purpose — it's the
most isolated and most likely to need `QtWebEngine`, the heaviest dependency
in the project.
