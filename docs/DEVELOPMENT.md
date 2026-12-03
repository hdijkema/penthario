---
title: Development
description: "Build and test penthario, and understand its native FLTK interface, PostgreSQL sessions and data flow."
---

# Development

The root CMake project builds the FLTK application by default. It requires a
C++17 compiler, CMake, libpq and the native libraries listed in
[dependencies](DEPENDENCIES.md).

## Windows

Use Visual Studio 2022 C++ tools, CMake and Ninja. The local scripts discover
Visual Studio with vswhere. `PGADM_CMAKE` and `PGADM_NINJA` override tool paths;
the defaults use CMake and Ninja from PATH.

For sibling penthario/fltk-cell/fltk-css/fltk-dock/fltk-toolbar development checkouts:

```powershell
.\build-fltk.cmd -DFLTK_DIR=C:/path/to/FLTK/CMake
ctest --test-dir build/fltk --output-on-failure
.\build\fltk\penthario.exe
```

For the distribution build, use `build-release.cmd`; it writes `build/Release`.
Pass the same explicit source overrides if the library releases are not yet
published. Windows uses `third_party/postgresql18/pgsql`, overridable with
`PGADM_POSTGRESQL_ROOT`. Runtime files and PostgreSQL notices are copied beside
the executable.

```powershell
.\build-release.cmd -DPGADM_FLTK_CELL_SOURCE_DIR=C:/devel/FLTK/fltk-cell -DFLTK_CELL_CSS_SOURCE_DIR=C:/devel/FLTK/fltk-css
powershell -NoProfile -ExecutionPolicy Bypass -File tools/package-windows.ps1 -InnoCompiler build/tools/inno-setup/ISCC.exe -TestInstaller
```

## Portable CMake entry point

```sh
cmake -S . -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
```

Linux GUI tests need a display, for example `xvfb-run -a ctest ...`. macOS uses a
native Apple Silicon bundle. Platform scripts document their system packages.

## Ownership and concurrency

`window_state` uses FLTK screen/work rectangles and scale to identify monitor
configurations. `Window` stores its normal rectangle, maximized flag, docking
snapshot and dialog rectangles under that key in the existing workspace JSON.
`DialogPlacement` restores one dialog before display and captures its final
rectangle on scope exit; it performs no file I/O. Fixed forms retain their
designed dimensions. Layouts are selected at startup and captured when saving;
monitor hot-plug does not rearrange an active workspace automatically.

Appearance is handled by `Theme`, which loads embedded CSS and optional local
overrides. Native property mapping and the shared palette are supplied by
`FLTK_Css::apply` and `apply_palette`. The application retains its theme policy.
`Window::applyTheme` refreshes dock panels, toolbar SVGs and each tab's syntax
colors. See [themes](THEMES.md) for selectors and the editable translation catalog.

`fltk-toolbar::Toolbar` owns and places the toolbar buttons and separators.
`Fl_Css_Widget<fltk_toolbar::SvgButton>` adds CSS painting to SVG buttons without
making fltk-toolbar depend on CSS. SVG image ownership and disabled images belong
to the toolbar library; penthario chooses icon colors and binds commands.

Each Session owns its libpq connection on one worker. The GUI consumes bounded
event batches, discarding stale execution generations. Catalog and administrative
work do not borrow a query transaction. Cancellation also covers connection
handshakes. Preview memory is bounded; full export streams on the session worker.
ToolJob runs PostgreSQL tools with private child environment credentials and
merged progress output. Passwords are never command-line arguments.

`Window::populateCatalog` consumes completed catalog rows on the GUI thread.
Schema requests combine `pg_class` relations and `pg_proc` routines into one
result; counted category nodes retain the database/schema target but are not SQL
objects. Routine leaves keep their OID and identity arguments, separating
overloads. `inspectObject` retrieves routine properties and `pg_get_functiondef`
by OID; relation definitions continue through pg_dump. Category captions are
localized separately from object identifiers. Browser UI tests feed isolated
catalog fixtures through this path without opening database connections.

`Window::renameDatabase` uses `renameDatabaseSql` to validate and quote identifiers,
then runs ALTER DATABASE through `sessionDialog` on a different maintenance
database. It refuses busy target sessions, closes idle sessions for that profile,
and leaves foreign connections to PostgreSQL's normal checks. Only server success
calls `databaseRenamed` to update and save the profile and query-tab targets;
catalog refresh reloads the affected server. Failed operations retain old targets.

STL models contain no widget pointers. ResultTable maps values to fltk-cell
renderers. Editor overlays belong to fltk-cell, separately from drawing. Keep
wrappers small; the XLSX wrapper only writes result cells and closes the workbook.

New query tabs use an explicit profile/database when supplied. Otherwise
`Window::newQuery` takes the selected browser node's target, then falls back to
the active tab or first profile. Creating a tab does not connect or execute SQL.
`Window::refreshLibrary` rebuilds the saved-query and history trees. FLTK's
`Fl_Tree::clear` deletes the root as well as its children, so each rebuilt tree
gets a new root before any parent-based `add` call. Profile removal follows the
same rule when rebuilding the connection browser.

`fltk-dock::Host` owns the central query tabs and the browser, query-library and
history panels. Panels can move to any edge, float, hide, or share a tabbed docking
area. Each frame owns its content even when a floating window becomes its physical
parent. `Window::save` serializes `Host::save_layout` into the workspace's `docking`
array; loading restores it by panel ID without opening database connections.
Query tabs and result tabs use `fltk_dock::Tabs`, which reuses `Fl_Tabs` event and
selection behavior. Query close requests pass through the existing busy,
transaction and unsaved-work checks. `View` reopens hidden panels or resets their
placement. Until the first fltk-dock source tag is published, configure with
`-DPGADM_FLTK_DOCK_SOURCE_DIR=C:/devel/FLTK/fltk-dock` (or your checkout path).

## Project homepage and About dialog

`docs/index.html` and its local stylesheets form the GitHub Pages homepage.
Jekyll converts the Markdown guides alongside it into HTML, using
`docs/_config.yml` and `docs/_layouts/documentation.html`. The documentation
layout supplies navigation, links back to the homepage and the same theme
control. Its logo and favicon are copies of `assets/icons/penthario.svg`
and `assets/icons/penthario.ico` under `docs/assets/`; refresh those copies when
the application branding changes. The site uses system fonts and no third-party
services. `dark.css` is enabled by default, including without JavaScript. The small
`theme.js` control switches between dark and light and remembers an explicit
choice in local browser storage when available. The racing elephant illustration is recovered from the
original artwork; provenance is recorded in `docs/assets/README.md`.

To publish at <https://hdijkema.github.io/penthario/>, select **Deploy from a
branch** in the repository's **Settings > Pages**, then choose the default
branch and `/docs`. There is no `.nojekyll` marker: GitHub runs its built-in
Jekyll build on publication. Application release workflows do not need to build
or deploy the website.

Markdown files remain the documentation source, with a small YAML title header.
`jekyll-relative-links` converts their existing `.md` cross-references to HTML
links, including anchors. The default layout and `jekyll-optional-front-matter`
also cover new Markdown pages without a header; the sidebar lists those pages
automatically. `assets/README.md` is source-only artwork information and is
excluded. The hand-written homepage has no documentation wrapper.
Its **Docs** navigation link jumps to a documentation overview containing direct
links to every guide. Jekyll generates this list from the documentation pages,
so adding a Markdown guide also adds it to the homepage and sidebar. The
homepage's `layout: null` header enables this Liquid rendering without wrapping
the complete HTML document in another layout.
Both navigation lists explicitly accept only `.md` and `.markdown` source files,
and the default documentation layout is scoped to those extensions. Theme
stylesheets, scripts and other generated assets are never documentation entries.

`LIBRARIES.md` links to the API references and usage examples maintained in each
widget library's own `docs/API.md`. This site documents Penthario's integration;
the library repositories own their APIs, examples and installation instructions.
Keep dependency release selection in `DEPENDENCIES.md`.

For local website builds, use Jekyll 3.10 and its `jekyll-relative-links`,
`jekyll-optional-front-matter` and `kramdown-parser-gfm` gems. These are website
tools, not application dependencies. From the repository root:

```sh
jekyll build --source docs --destination build/pages/penthario
python tests/check-site.py build/pages/penthario
python -m http.server 8000 --directory build/pages
```

Open `http://localhost:8000/penthario/`. The destination deliberately includes
the configured `/penthario` base path so local asset and documentation URLs
match GitHub Pages. Preview the generated site: the source `docs/index.html`
contains Liquid markup for the documentation list and is not a standalone HTML
preview.

### Search discovery and Google verification

`_includes/seo.html` supplies page titles, descriptions, canonical URLs and
Open Graph/social preview metadata. The homepage also describes the project as
a SoftwareApplication using JSON-LD. Guide descriptions live in Markdown front
matter; `_config.yml` supplies the fallback description and preview image.

Jekyll generates `sitemap.xml` from the homepage and Markdown documentation,
using the configured HTTPS host and `/penthario` base path. Assets and Google
verification files are not sitemap entries. No additional Jekyll plugins are
required. After publication, submit this URL in Google Search Console:

<https://hdijkema.github.io/penthario/sitemap.xml>

Google HTML verification files in `docs/google*.html` are copied byte-for-byte.
Use the URL-prefix property `https://hdijkema.github.io/penthario/` in Search
Console, and retain the verification file after verification succeeds.

Robots rules belong at `https://hdijkema.github.io/robots.txt`, outside this
project site's publishing root. A `/penthario/robots.txt` file would not control
crawling. No robots file is needed to allow crawling; if the domain-root site
already has one, its owner can add the sitemap URL while preserving existing
rules. This repository does not change that separate site. See Google's
[robots.txt location requirements](https://developers.google.com/crawling/docs/robots-txt/create-robots-txt).

`Window::about` keeps the application logo and uses FLTK's `Fl_Help_View` for
the fixed HTTPS homepage link. FLTK supplies link hit-testing, the hand cursor
and the platform browser launcher. Only application-owned markup is supplied;
no general HTML renderer or CSS-library changes are required.

## Verification

`ctest` covers core behavior, real XLSX ZIP/XML output and native GUI rendering,
editor behavior, translations and workspace restoration. It needs no database
or credentials.

Interactive UI tests are enabled by default for local builds. Use
`-DPGADM_FLTK_UI_TESTS=OFF` for the smaller noninteractive test suite used by
Actions. Configure with `-DPGADM_FLTK_TESTS=OFF` to omit all application tests.
The package scripts keep their isolated application startup checks enabled.

Local integration is explicit and is not a CI database service:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run-fltk-integration.ps1
```

It creates its own PostgreSQL cluster and disposable databases, checks ownership
before mutations, and shuts that cluster down. Never point it at an existing
server. Packaging checks use private settings and installer identities.

## Penthario product identity

The product, executable and package name is Penthario (`penthario` in paths and
commands). Renaming the source checkout directory requires reconfiguring
existing CMake build directories.

The application ID `io.github.hdijkema.AltPgAdmin`, workspace directories and
credential service remain stable for existing installations.
Profile IDs, credentials and saved queries therefore need no migration. The
Windows installer keeps its upgrade identity, replaces the old executable and
shortcuts, and retains user data. Debian packages replace/conflict with the old
package names. The website also retains its existing theme-preference storage
key; public links and canonical URLs use `/penthario/`.

Internal `pgjr` namespaces and `PGADM_*` build options remain source/build
compatibility names. New package artifacts and CMake application/test targets
use `penthario`. The existing screenshot is explicitly labelled as an earlier
build; its pixels and the existing application artwork are unchanged.

## Windows FLTK SDK configuration

A Release application must use a Release FLTK SDK. CMake normally allows an
imported Debug library as a fallback when no Release library was installed.
FLTK's Debug WinMain intentionally allocates a console, even for a Windows GUI
executable. The application disallows that fallback and the Windows packager
checks `Console window: none` in the isolated startup report. Build FLTK itself
in Release, or let FetchContent build the selected FLTK release with the app.
Keep a Debug SDK in a separate prefix when both configurations are needed.

## Website theme control

The homepage and documentation layout start with `data-theme="dark"`.
`theme.js` restores a saved light/dark choice before the body paints and attaches
the keyboard-accessible header button. The preference uses the site's own
`data-theme-key` in local storage; storage failures do not prevent switching.
The default is dark even when the operating system prefers light. Without
JavaScript, the pages retain their default dark appearance.

## Explicit SQL actions and background recovery

The native GUI resolves `QueryAction` through `executionRange` in core before
submitting any work. The editor context menu, main menu and toolbar use that same
entrypoint. F5 runs the cursor statement; Shift+F5 the selection; Ctrl+F5 the whole
script; F7/Shift+F7 Explain/Explain Analyze a selection or current statement. The
explicit commands keep fixed meanings; toolbar Play follows the output page and
its editable ANALYZE option, with a matching tooltip and inline warning. Full CSV/XLSX reruns the entire script
only after explicit confirmation; retained export never reruns it.

`Session` owns libpq on its worker. Structured `SqlError` events carry SQLSTATE,
statement index and UTF-8 byte position. `QueryTab` maps EXPLAIN prefixes and selected
ranges back to an immutable editor snapshot. Go to SQL error refuses stale offsets
if that text has since changed. Commit/Rollback use the same idle tab session;
transaction-control batches preserve the result preview and failed transactions
expose Rollback instead of an apparently successful Commit.

`ResultTable` retains source batches separately from filtered/sorted visual row
references. Find follows visible data cells; Copy follows the visible order.
CSV/XLSX export explicitly includes **all retained loaded rows**, irrespective of
a local filter. Server-wide filtering/sorting remains explicit SQL (`WHERE` /
`ORDER BY`), not an implicit re-execution. Clipping and server counts remain visible.
Local matching folds ASCII case; it is not language-aware Unicode collation.

`Window::workspace` copies the current workspace without persistence IO. Every five
seconds `pump` submits a value snapshot to
[WorkspaceRecovery](../src/fltk/recovery.h.design.md). The worker coalesces snapshots,
serializes/writes them atomically, and retains one validated previous generation.
A normal save flushes outstanding work before publishing settings, invalidating
older recovery copies. Restart restores SQL/active tab/cursor/dirty state without
creating sessions or replaying SQL. Use one process per settings path. See
[crash test](../tests/check-sql-recovery.py.design.md) and
[worker design](../src/fltk/recovery.cpp.design.md) for limits and failure handling.

## Query save/edit interaction

Window::queryDetails composes native inputs, editable categories, inline validation
and explicit replacement consent in one themed modal. Save-as and metadata editing
share the form. Cancel publishes nothing; bindings change only after persistence.
Ctrl+S for a bound library query is direct. QueryLibrary::edit updates name/category
together; save restores SQL on a reported metadata failure. File designs document
cross-file crash/concurrent-writer limits; no database/dependency is introduced.


## Shared themes and native input correction

FLTK_Css::theme_source provides the canonical library CSS for light/dark/classic/
office. Penthario appends only SQL/result/icon overlays and then user CSS. Its
save/edit form uses Fl_Css_Input and Fl_Css_Input_Choice for consistent CSS frames,
with an explicit helper gap and aligned captions. Theme source details and the
build-time C++ embedding contract are in docs/THEMES.md.

fltk-dock 0.2.3 resets content routing on every new press: native children may
consume their release without notifying tab ancestors. Source and installed SDK
regressions prove a following single tab click selects its page. ResultTable wheel
handling advances rows per Windows preference (or pages), retaining native scroll
callbacks, horizontal handling and selected values. Neither fix runs SQL.

## SQL copying for JavaScript

Edit and the SQL context menu call SqlEditor::copyJavascriptArray on the GUI
thread. SqlEditor::javascriptArray copies the selection, or the whole buffer if
unselected, and delegates to core's pure sqlJavascriptArray. It splits on LF and
uses the existing JSON serializer plus escaped JS line/paragraph separators.
Only successful conversion publishes to native clipboard 1; errors are shown in
a translated alert. No session, saved query, buffer, caret or undo state changes.
Core tests prove exact LF-join reconstruction; native tests prove editor scope and
translated menu discovery without changing the OS clipboard.

## About inventory and release version

Penthario 0.4.7 uses fltk-css 0.2.0 shared menu metrics: apply_palette activates
the global ten-pixel extra row space without changing font size or hit testing.
Horizontal menu geometry remains native. The CSS public style value has grown,
so rebuild dependent source targets with its matching headers/library.

Window::about is implemented in about.cpp. AboutLibraries.cmake resolves actual
configured target/package versions into libraries.h; runtime libpq and compiled
JSON/FLTK versions supplement it. Native Help views show translated table headings
and homepage/license links under a second tab. No query or network request is
needed to view it. Full third-party notices remain part of the existing packaging.

The About logo is rasterized from the embedded SVG and composited against the
themed page in CPU memory before native drawing. Its owning RGB image bypasses
Windows alpha transfers without adding a file dependency. Resolution follows
the highest connected screen scale, with a fixed logical size. Native UI tests
check rendered artwork and theme corners in all four themes; the reported Server
2019 display environment still needs direct confirmation.

## Native menu gutters and selection roles

CSS 0.3.1 copies the active menu style and keeps a narrow native popup frame.
A native label callback measures/draws eight logical pixels inside each normal
row edge, so the hover highlight includes that space. Main menu owners are styled
through ordinary apply; late SQL/result/library contexts call apply_menu_defaults
after adding items. Native copy-on-write preserves readonly menu arrays and the
current selection; item pointers may move on first styling. Menu strings remain
unchanged. Checks, shortcuts, activation and submenu behavior stay native.
Ownerless/OS popup and custom label paths retain their native geometry.

Tabs use selection_color as a surface, while trees/lists use it as selection
fill. Canonical CSS now gives tabs neutral active surfaces and uses blue values
which yield readable text through FLTK's actual contrast chooser. Existing dock
tab painting remains the docking component's responsibility. Classic is still a
CSS palette with the base native scheme; there is no true CSS-disable switch yet.
A future restart-based native mode must avoid adapter/native mutations at startup;
live switching would also require restoring earlier palette/font/boxtype state.

## License grants and removal of unused migration

The eleven original fltk-* libraries now use LGPL-2.0-only WITH FLTK-exception
under the owner-approved grant. External notices and the separate engine/app
licenses are unchanged. Penthario ships matching widget notice copies, pins the
four source commits in direct/offline builds and labels them in About accordingly.

The legacy INI workspace import menu, host implementation, reader, declarations
and isolated fixture are removed. JSON workspace/monitor layout, SQL recovery,
native vault identity and current query file/library behavior are retained.
The dock float glyph now shows two complete overlapping window outlines without
changing its hit rectangle or float/redock action.

## Dock tab page edges

fltk-dock 0.3.0 suppresses the redundant native five-pixel selection strip during
Tabs drawing. Its custom tab painter retains the requested fill/accent while the
page's first pixels are no longer covered/clipped. Page positions and float-icon
coordinates are unchanged. Static consumers rebuild with matching Tabs headers.

## Native menubar join

CSS 0.3.2 changes a native menubar's default raised box to flat geometry. FLTK's
separate active title window then has only its one-pixel seam above the pulldown,
without the raised-box gap. The pulldown frame, side/bottom insets and internal
row padding are unchanged. Explicit custom bar boxes remain caller-owned.

## Translation coverage and 0.4.8

The editable catalog contains 425 en/nl/de source IDs. Native widget/menu
localization handles static captions; dynamic UI messages explicitly call tr at
display time. tests/check-translations.py also checks literal source IDs, native
alert calls, menu-path components and printf/Qt placeholder consistency. This is
a guard for these source forms, not a C++ parser or proof about all runtime data.

Session completion events publish elapsed_ms/cancelled/detail alongside raw text.
The GUI-only eventText helper builds translated completion and transaction status;
no worker reads global UI locale. Exact known diagnostic IDs can be translated at
the boundary. SQL, identifiers, query/category names, result cells, PostgreSQL/OS
diagnostics and technical tool logs retain their original text. A native test
covers all three languages and unchanged server text. GUI operations and exception
handling are documented in the adjacent source designs.

The release base is 0.4.12. CMake is the
single version source for executable resources, About and default packaging;
release workflows may override it with a validated matching release version.
See [current release notes](RELEASE-0.4.12.md) and
[0.4.8 feature notes](RELEASE-0.4.8.md).

Release CI now starts automatically only for release: published; draft creation,
ordinary/tag pushes and PRs do not trigger coordinated builds. Manual retries
remain available. The resolver validates the release action/tag before exposing
release metadata. macOS install, SDK prefix and license lookup all use Homebrew
libpq. See [CI](CI.md) for existing-tag behavior and retry/release instructions.

macOS CI now selects ad-hoc signing by default for both versioned/development
packages. The shell selection step clears inherited identity/notary variables;
the guarded Developer ID step is opt-in. The DMG/report documents the selected
mode. No Apple account is needed for the default build. Detailed inputs and
ownership are in the [macOS packaging guide](MACOS-PACKAGING.md).

## Native recovery clock portability

Version-1 recovery baselines keep the native file-clock tick count as a lossless
decimal string. recovery_stamp.h handles both 64-bit and libc++ extended integer
representations without to_string overloads or narrowing, preserving existing
checkpoint values. Core fixtures cover an existing-settings baseline and a later
normal save; a standalone standard-library test covers scalar boundaries.

The macOS workflow compiles/runs that test before vendor installation. A manual
macOS package run on main with an empty version and ad-hoc signing tests the full
pipeline without creating a tag/release. Windows installer/ZIP jobs in the release
workflow remain unchanged. See [CI instructions](CI.md).

## Editing result names from SQL

SqlEditor context naming resolves the clicked statement through splitSql. Core
returns exact leading annotation spans, so the GUI can insert, rename or remove
result names without interpreting strings/comments independently. One native
buffer replacement preserves Undo and adjusts the original caret/selection. The
host modify callback still handles dirty state and recovery; this action never
executes SQL or changes the saved-query library. Result annotations remain normal
SQL comments and therefore travel with saved files and JavaScript-array copying.
