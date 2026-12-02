# Application wiring and query lifecycle

Window builds native menus/docking/query pages, restores an explicit workspace and
drains session worker events. QueryTab composes editor, result grid, messages and
execution-plan options. resize uses actual native tab page bounds.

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
