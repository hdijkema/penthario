# Penthario 0.4.12

**A lightweight PostgreSQL administration tool.**

Penthario brings SQL editing, database browsing, result export and everyday
administration into a focused native desktop application. Work in independent
query tabs, each with its own PostgreSQL session and transaction.

## In this release

- **Name results from the SQL context menu.** Right-click a statement and choose
  Set result name to add, change or remove its heading. Existing annotations are
  prefilled; edits support Undo and remain ordinary SQL comments.
- **Clearer execution hints.** The Play tooltip distinguishes the cursor query
  (F5) from the entire script (Ctrl+F5). Dutch/German menu captions explicitly name
  these scopes. Enable Intermediate results to retain every statement result.
- **More portable About logo drawing.** The logo is composited against the active
  theme before drawing, avoiding display-driver transparency transfers. This
  addresses the rendering path implicated by a missing logo reported on Windows
  Server 2019; confirmation on that server is still pending.

## What you can do

- **Write and run SQL.** Syntax highlighting, completion, search and replace,
  query history and explicit commands for the current statement, a selection
  or an entire script. Copy SQL as a JavaScript array when embedding queries
  in application code.
- **Browse database objects.** Explore databases, schemas, tables, views,
  materialized views, sequences, foreign tables, columns and routines. Inspect
  object properties, function signatures and definition SQL.
- **Work with results.** View multiple statement results, search loaded cells,
  filter and sort loaded rows, inspect large text or binary values, and copy
  results to the clipboard. Export loaded results to CSV/XLSX, or execute SQL
  directly to a full export beyond the bounded preview.
- **Inspect execution plans.** Use EXPLAIN or EXPLAIN ANALYZE with configurable
  options and TEXT, JSON, XML or YAML output. ANALYZE executes the SQL; plan-mode
  changes are rolled back, although sequence and external effects may persist.
- **Control transactions.** Use visible Begin, Commit and Rollback actions,
  separate transaction state per query tab and clear failed-transaction feedback.
- **Organize your work.** Save named queries in categories, rename tabs, arrange
  dockable panels and restore your workspace. Periodic background recovery helps
  recover unsaved SQL after an unexpected shutdown.
- **Administer PostgreSQL.** Create, rename, back up, restore and drop databases;
  manage server roles and database privileges; run VACUUM, ANALYZE and REINDEX.
- **Choose your interface.** Dutch, English and German; Light, Dark, Classic and
  Office themes; remembered window placement. Saved connection profiles can use
  the operating system's credential store for passwords.

Database operations use the connected PostgreSQL role's permissions. SQL,
identifiers, result data and technical server diagnostics retain their original
contents and spelling.

## Packages

- **Windows x64:** setup.exe installer and portable ZIP.
- **macOS Apple Silicon:** DMG for macOS 15 or newer.
- **Debian 12/13:** packages for amd64 and ARM64, including suitable 64-bit
  Raspberry Pi systems.
- **Linux x86_64:** Flatpak bundle.

## Opening the macOS package

The macOS application is **ad-hoc signed and not notarized by Apple**. macOS may
warn or block the first launch. The DMG includes a short opening guide; see also
[Apple's instructions for opening downloaded applications](https://support.apple.com/en-us/102445).

[Project homepage](https://hdijkema.github.io/penthario/) |
[User guide](https://github.com/hdijkema/penthario/blob/main/docs/USER-GUIDE.md)
