## Penthario 0.4.11

- Fix macOS compilation of SQL recovery timestamps while preserving their full
  precision and existing checkpoint compatibility.
- Add early native file-clock checks and additional recovery regression tests.
- Retain ad-hoc macOS packaging without an Apple Developer ID, and Windows
  setup.exe/portable ZIP builds.

The manual macOS workflow from main was reported green after the fix.
[Detailed 0.4.11 notes](docs/RELEASE-0.4.11.md).

## Penthario 0.4.10

- Default macOS builds to ad-hoc signing without Apple notarization or a Developer
  ID account. Apple credentials are only required for explicitly selected
  developer-id mode.
- Include a first-launch notice in the DMG and expose the signing mode in build
  reports. macOS may require per-app approval when opening this package.
- Add signing-mode regression tests; retain all 0.4.9 packaging/trigger fixes and
  earlier application features/translations.

[Detailed 0.4.10 notes](docs/RELEASE-0.4.10.md).

## Penthario 0.4.9

- Fix the macOS build: use Homebrew `libpq` consistently for installation,
  SDK discovery and dependency-license collection.
- Start automatic cross-platform builds on release publication, instead of
  every push, pull request or tag push. Manual builds remain available.
- Add regression checks for Homebrew packaging and release-trigger routing.

All 0.4.8 application features and Dutch/German translation improvements are
retained. [Detailed 0.4.9 notes](docs/RELEASE-0.4.9.md).

## Penthario 0.4.8

Changes since 0.4.6 (including the unreleased 0.4.7 work):

- Expanded Dutch/German translations, including confirmation dialogs, search,
  progress, connection and transaction status. Translation checks now inspect
  source message IDs and menu captions as well as catalog/format consistency.
- Clear statement/selection/script execution and Explain commands, contextual
  plan execution with editable ANALYZE, and visible transaction controls.
- Loaded-result search, sorting/filtering, precise error navigation and periodic
  recovery of unsaved SQL. Combined query save/category forms and SQL copying as
  a JavaScript array.
- Shared light/dark/classic/Office themes, internally padded menus, consistent
  selection colors, improved dock tabs and table wheel scrolling.
- About > Libraries with actual versions, licenses and project links. Shared
  widget libraries use LGPL-2.0-only WITH FLTK-exception.

[Detailed 0.4.8 notes](docs/RELEASE-0.4.8.md).
PostgreSQL/system diagnostics and technical tool logs retain their original text.

## A lightweight PostgreSQL administration tool.

## *Less machinery. Magical in name only.*

Penthario brings SQL editing, database browsing and everyday administration 
into a focused desktop application. Its C++/FLTK interface is designed for 
quick startup and responsive interaction.

## Highlights

- **A workspace that fits your workflow.** Independent query tabs, dockable panels,
  and remembered window sizes, positions and layout, including per-monitor
  configurations. Saved tabs retain their SQL, names and database targets.
- **Dark by default.** Choose Dark, Light or Classic, or customise the appearance
  with local CSS. Existing saved theme choices are preserved.
- **A clearer database browser.** Separate groups for tables, views, materialized
  views, sequences, foreign tables, functions, procedures and trigger functions.
  Function overloads show their signatures; object properties and definitions
  are available for inspection.
- **Database renaming from the context menu.** Rename a database and keep its
  query-tab targets in sync. Active queries must be stopped first; the dialog
  explains how existing connections and transactions are handled.
- **Practical SQL and result tools.** Syntax highlighting, search and replace,
  completion, query history, categorised saved queries, execution plans,
  clipboard copying, and CSV/XLSX export, including full-result export beyond
  the on-screen preview.
- **Everyday administration.** Backup and restore, database creation and deletion,
  server roles, database privileges, and VACUUM, ANALYZE and REINDEX.
- **Desktop packages.** Windows installer and portable ZIP, Apple Silicon macOS
  DMG, Debian amd64/ARM64 packages and an x86_64 Flatpak bundle. The macOS build
  has been reported working out of the box on a MacBook Air M1.

The interface is available in Dutch, English and German.

[Homepage](https://hdijkema.github.io/penthario/) ·
[Downloads](https://github.com/hdijkema/penthario/releases) ·
[User guide](docs/USER-GUIDE.md)
