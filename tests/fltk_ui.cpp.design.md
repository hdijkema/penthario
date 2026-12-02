# Isolated native UI qualification

The executable uses explicit synthetic profiles/workspaces/queries/results and
internal FLTK event dispatch. Existing catalog/window/theme/result checks remain.
New interactions toggle actual execution-plan checkboxes through nested tabs, open
native result/editor/library popups, select retained data and verify exact numeric
TSV. The Save popup calls a test-owned counter rather than persistence.

Saved-query copy retains the current target/name and dirty semantics; double-click
on an already selected leaf opens exactly one new tab without connecting/executing.
Context cancellation opens/deletes nothing. Standard input and application search
dialogs are checked after both dark and light changes using resolved palette RGB
(the native window can store an indexed color). No OS clipboard operation, live
database mutation, user workspace or secrets are used by these scenarios.
