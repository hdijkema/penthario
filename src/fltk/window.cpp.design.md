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
