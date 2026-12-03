# Application wiring and query lifecycle

The ordinary Play tooltip explicitly names the statement at the cursor (F5) and
the entire-script shortcut (Ctrl+F5). Plan-page tooltips retain F7/Shift+F7. This
clarifies scope without changing the execution policy or keyboard meanings.

Window builds native menus/docking/query pages, restores an explicit workspace and
drains session worker events. QueryTab composes editor, result grid, messages and
execution-plan options. resize uses actual native tab page bounds.

Edit > Copy as JavaScript array delegates to the current SqlEditor, which owns
selection-versus-whole-buffer scope and clipboard publication. The same action is
in the editor context menu. Window does not duplicate escaping or execute SQL.

Result callbacks route retained-preview CSV/XLSX export; SqlEditor saving reuses
saveNamed. Saved-query tree reselect callbacks permit double-click on an already
selected query; only a mapped leaf and the appropriate press trigger open/menu.
openNamed reads library content before replacing state. New tabs retain saved-query
identity/column widths without SQL. Copy-to-current confirms unsaved edits, rejects
a running session and replaces only SQL text, marking it dirty and retaining target.

New profile/detail dialogs apply the active theme explicitly. Existing theme/menu/
recovery policies remain host responsibilities. Native UI tests use synthetic
workspaces, no server execution and actual event/context/Cancel paths.

## Explicit execution and diagnostics

Menu, the standard FLTK toolbar dropdown and editor context actions select
QueryAction; F5 always resolves the
cursor statement. Selection never falls back to all SQL. Explain uses a selection
or current statement, builds prefixes explicitly, and rejects already-EXPLAIN SQL
so plain Explain cannot accidentally preserve ANALYZE. Full export runs the whole
script only after confirmation; retained export never executes SQL.

Each request retains the original editor snapshot and source/prefix map. SqlError
events record statement/SQLSTATE/line and enable Go to SQL error; changed editor
text prevents stale navigation. Transaction controls enqueue on the active tab's
existing idle session. Control result batches are logged without replacing the
result preview. Failed transactions expose Rollback and block Commit.

Result filter/find inputs operate on retained row references. Context sorting is
local; all-loaded exports remain independent of filtering. Empty results show a
next-action hint and the target strip distinguishes disconnected/working states.

workspace builds a value snapshot without file IO. Every five seconds pump submits
it to WorkspaceRecovery; the writer serializes/publishes off-thread. save flushes
the writer before normal publication, so stale checkpoints cannot resurrect closed
tabs. Startup restore does not create sessions or execute recovered SQL.


## Contextual Play and editable ANALYZE

Toolbar Play follows the active output page. On Execution plan, the checked
ANALYZE option selects Explain Analyze, otherwise Explain. An inline warning
under the options explains actual execution and rollback limits. The tooltip names
F7/Shift+F7. Explicit commands and F5 retain their fixed scope. planOptionsChanged
updates timing availability and warning layout after native input/explicit actions.
Library save-as is implemented by the shared queryDetails form in library_ui.cpp.

Plan execution failures remain visible on the plan page, including their error
text. This preserves contextual Play intent on retry instead of switching it to
ordinary SQL execution through an automatic Messages-page change.

## Shared themes and tab/wheel regressions

The theme menu includes Office and retains per-workspace selection. Generic base
CSS lives in fltk-css; this app composes SQL/result/icon overlays. Native app tests
alternate document/output tab clicks after editor/table/checkbox input and verify
system-row wheel movement without changing settings or accessing user data.

Window::about now lives in about.cpp, isolating the tabbed identity/dependency
dialog and its generated build metadata from query orchestration.

File no longer exposes the legacy workspace import submenu. Current JSON restore,
automatic SQL recovery and file open/save behavior remain available.

Dynamic catalog/connection messages, query creation, execution explanations and
cell/file confirmations now resolve current translations at display time. poll
uses eventText for worker completions; SQL, server error text and identifiers are
preserved. Missing-language lookup still falls back to the source ID.
