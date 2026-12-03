---
title: User guide
description: "Connect to PostgreSQL, browse objects, write SQL and export query results with penthario."
---

# User guide

## Windows installation

The installer offers installation for the current user or for all users.
The current-user mode is the default and uses
`%LOCALAPPDATA%\Programs\penthario`; all-users mode requests administrator
rights and defaults to `C:\Program Files\penthario`. Start-menu and optional
desktop shortcuts follow the selected scope. Workspace files and credentials
remain private to each user in either mode.

For unattended installation, select the scope explicitly with `/CURRENTUSER`
or `/ALLUSERS`. Updates normally reuse the previous installation scope and
directory. An explicit scope switch is a separate installation, not a migration
or removal of the other scope. The portable ZIP remains an alternative.

## Connecting

Create a server profile with host, port, user and a maintenance database (usually
`postgres`). Connecting loads the database browser. Right-click a database to
open a query tab there; each tab displays its own database target and owns a
separate PostgreSQL session. Tabs reconnect when their profile is connected,
but saved SQL is never executed automatically.

Remember password uses the operating system's credential vault, not the JSON
workspace. Removing a profile does not drop a database. A missing role during
restore must be created with suitable privileges using Server roles and privileges
or SQL; PostgreSQL roles belong to the server, not to one database.

## Browsing schema objects

Expand a schema to see counted groups for Tables, Views, Materialized views,
Sequences, Foreign tables, Functions, Procedures and Trigger functions. Tables
include partitioned tables. Relations expand to their columns; routines are leaves.
Expand a group to see its objects. Category names are translated; SQL identifiers
retain their exact spelling.

Function and procedure names include their identity arguments, so overloaded
routines remain distinct. **Inspect object** shows properties and **Definition
SQL** shows the reconstructed CREATE OR REPLACE statement, which can be copied or
saved. Inspection uses the routine's OID in the selected database; opening a query
from a routine or category does not invoke a function or procedure.

The browser currently covers these relation/routine groups, not every object
category offered by pgAdmin 4. Aggregates, types/domains, operators, full-text
search objects and system-schema navigation are not yet separate browser sections.

## Editing and saved queries

F5 runs the SQL statement containing the cursor. Shift+F5 runs only selected SQL
(and does nothing without a selection); Ctrl+F5 runs the entire script. The same
commands are in Query, the toolbar Execution actions dropdown and the editor context menu. The explicit keyboard/menu commands keep fixed meanings. Toolbar Play follows
the selected output page: on Execution plan it requests a plan, with actual
execution when ANALYZE is checked. Its tooltip names the selected action. Execution stops at the first SQL error. Ctrl+Space offers keyword/catalog completion;
Ctrl+F searches and Ctrl+H opens replacement. Tab/Shift+Tab indent a selection,
Ctrl+/ toggles line comments. Ctrl+S saves the SQL file or named query. F2 renames
the tab; Ctrl+W closes it with a prompt for unsaved changes.

Use **Edit > Copy as JavaScript array**, or right-click in the SQL editor, to copy
selected SQL as an array literal with one string per line. Without a selection it
copies the entire query. Quotes, backslashes and control characters are escaped;
Unicode, blank lines and trailing newlines are retained. For example:

```javascript
const sql = [
  "SELECT name",
  "FROM people;"
].join("\n");
```

The clipboard contains just the array (no variable declaration or `.join` call).
Joining with `"\n"` restores the copied SQL, including line endings and comments.
Copying does not execute SQL or modify the editor.

Save named query stores SQL in the query library, with an optional category and
column widths. The right panel opens these queries and earlier history entries.
Use Query > Saved queries > Refresh after changing SQL files outside the application.
Closing the application normally restores tab SQL, names, database targets,
cursors and widths on the next launch. Open connections are not persisted.

The toolbar provides connection/profile, new query, explicit execution and cancel
actions, plus Begin/Commit/Rollback for the active tab connection.
Hover for translated tooltips. Search and editing commands are under Edit; named
query operations are grouped under Query > Saved queries. Language is under
View > Language, with Help as the final main menu.

Drag the horizontal separator above the output tabs to give the editor or results
more height; double-click it to reset. The ratio is saved separately for each tab.

## Results and exports

Intermediate results retains the result sections of each statement in a single
continuous table. Add `-- @resultaat: A descriptive heading` before a statement
to name its section, or right-click that statement and choose **Set result name**.
The prompt prefills an existing name; leave it empty to remove the annotation.
This changes only the SQL comment and supports Undo; it does not save a query in
the library or execute SQL. Use **Ctrl+F5 (Run script)** with **Intermediate results**
enabled to collect all named sections. F5/ordinary Play runs only the statement at
the cursor. Drag column-header boundaries to adjust widths. For a single
result, the fixed column header contains the actual column names. Double-click
a cell for wrapped text or paged binary/hex details; copy/save accesses the retained
value, with a warning if it was clipped.

Filter loaded rows narrows the local view; Find loaded cells advances with Enter
and wraps through visible cells. Right-click a column/cell to sort ascending or
descending within each loaded result section. These operations never rerun SQL,
search server rows outside the preview, or imply the server's collation. Numeric
sorting preserves exact decimal values. Local text matching folds ASCII case.

Copy follows the visible rows/order. Export all loaded rows as CSV/XLSX includes
all retained rows, even if a local filter hides some. Run script to full CSV/XLSX
confirms re-execution of the **entire script**, then streams to a file beyond preview
limits. This can repeat writes and can return newer data than the displayed rows. A failed/cancelled
export leaves an existing destination intact. Multiple results get headings and
completion information. XLSX values are strings to preserve precision and prevent
formula evaluation. Read the limits in [FLTK implementation](FLTK.md).

## Execution plans

Use Explain (F7) or Explain Analyze (Shift+F7), from Query, the toolbar or the
editor context menu. They use the selection, or the cursor statement if none.
Choose TEXT/JSON/XML/YAML and other options on the Execution plan page; opening
that page alone does not request a plan. The ANALYZE checkbox is editable; checking it shows an inline warning that
SQL will actually execute. Play on this page follows that option. SQL already containing EXPLAIN uses Run statement instead.
Explain Analyze actually executes SQL;
the application rolls back the plan transaction or uses a savepoint inside an
existing transaction. Sequences and external effects are not reversible.

## Transactions and SQL errors

Begin opens a transaction on the active tab's connected, idle session. Commit
makes its changes permanent; Rollback discards them. These actions preserve the
result preview. The target strip shows Autocommit, Transaction open or Transaction
failed - Rollback required. Commit is blocked in the failed state; Rollback recovers
it. SQL BEGIN/COMMIT/ROLLBACK remains available. Closing a tab/connection ends its
session, so do not expect an uncommitted transaction to survive restarting.

Messages show SQLSTATE and the failing statement/line when the server reports an
SQL error. Go to SQL error moves the editor cursor to that location. If you have
edited the SQL since execution, Penthario keeps the diagnostic associated with the
executed version and refuses to navigate using stale positions.

## Administration

Use the database/object context menu for backup, restore, properties, maintenance
and database creation/deletion. **Rename database...** is available when a database
is selected. Enter the new name and a different maintenance database. Renaming
closes this profile's idle sessions to the target database, rolling back open
transactions; stop running queries first. Connections from other clients or profiles
are not forced closed. PostgreSQL checks ownership and permissions. After success,
the browser reloads and this profile's query tabs and maintenance database setting
follow the new name. Scripts and custom tab names are preserved.

Backups use pg_dump; archives restore with
pg_restore, SQL files with psql. Restore stops on the first error and uses a single
transaction. Inspect the log, not just elapsed time. Cancellation can take time
while a tool/server finishes its current work.

VACUUM/ANALYZE/REINDEX run separately from query transactions. Role management
covers attributes, memberships and database privileges; the connected user needs
PostgreSQL's required permissions. General object creation remains available via
SQL. Use PostgreSQL tools for COPY protocol streaming.

## Appearance

Use **View → Theme** to select Light, Dark, Classic or Office. You can load, reload and
save custom CSS there too. The workspace remembers your theme and custom file.
See [themes](THEMES.md) for examples and supported selectors.

## Settings and workspace storage

The workspace remembers the main window's position, normal size and maximized
state, plus docked/floating panel placement, sizes, grouping and visibility.
These layouts are stored separately for each monitor arrangement, resolution,
work area and scaling configuration. The appropriate layout is restored at
startup; up to sixteen configurations are kept. A new configuration starts with
a centered main window and the last saved panel arrangement. Floating windows
are kept within an available screen.

Cell details, object properties and task-log dialogs remember their position and
resizable dimensions. Fixed forms, Find/Replace and About remember position;
their control layout keeps its designed size. Object properties also remembers
column widths and its selected page. Native file pickers and standard message
boxes retain their platform behavior; brief credential/export progress indicators
do not save geometry. Query splits, column widths and the selected result page
are restored with each tab. Settings are written on normal exit and existing
workspace-save actions. Every five seconds, background recovery also captures
unsaved SQL and its tab/cursor state. Restart can restore these checkpoints without
connecting or replaying SQL. Edits since the last checkpoint can still be lost.

All of this uses the existing JSON workspace; no additional preferences library
is needed. Recovery uses adjacent .recovery and .recovery.previous files, with
atomic publication and a validated previous generation if the newest is damaged.
A newer normal settings save takes precedence. Recovery IO failures are reported
without blocking an independent normal save. Use one process per settings path.
Dialog rectangles are checked against the
current screens before display, including after a monitor is disconnected.

See [workspace storage](FLTK.md#workspace-storage) for settings locations.
There is no legacy INI import action. Use `--language nl`, `en` or `de` for an
explicit interface language. Technical/server messages may remain English.

See [development](DEVELOPMENT.md) for building and tests, and
[CI](CI.md) for package/release generation.


### Saving library queries

Save as named query (Ctrl+Shift+S) opens one Save query form with Name and Category.
Category offers existing values and accepts new text; leave it blank for none.
Invalid names/collisions appear inline. Replacement requires explicit checkbox
consent; rename never replaces another query. Cancel changes no files or bindings.
Ctrl+S on an existing library query saves directly and shows Query saved. Rename /
category reuses the same themed form, preserving SQL and widths.


The shared standard themes are maintained in fltk-css, with Penthario-specific
SQL/result/icon overlays. CSS-aware Name/Category fields retain visible frames in
all themes, including the opened category list. Table wheels move rows according
to the system setting; horizontal scrolling and selection stay independent.

## About and library versions

Help > About has an application tab and a Libraries tab with versions, license
labels and clickable project/license references. Versions describe this build and
its loaded PostgreSQL client library, independently of the server you connect to.
The inventory is available offline; following external links opens your browser.
Full bundled third-party notices are also shipped with the application.
