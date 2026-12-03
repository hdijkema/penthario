# Application and query-tab ownership

Window owns query tabs, settings, theme, library/history trees and worker lifetimes.
Each QueryTab owns text buffers and session; native groups own child widgets.
It drains immutable session events on the GUI thread. Result export and named-query
save callbacks route back to Window; editors/results never own storage policy.

openNamed creates a new tab by default, without executing SQL. Copy-to-current
retains its profile/database/name and source binding, confirms dirty text and rejects
a busy session. libraryMenu uses the selected clicked entry; libraryAction retains
the existing rename/category/delete confirmations. No category-row action executes.

QueryAction is explicit across entrypoints. QueryTab retains execution_snapshot,
source/prefix mapping and a diagnostic cursor, separate from mutable editor text.
control_request distinguishes transaction responses from ordinary result batches.
Filter/search and error-jump widgets are owned by native groups. Window owns the
background WorkspaceRecovery; only immutable value snapshots cross that boundary.

Play is a distinct contextual toolbar entrypoint: the plan output page and its
editable ANALYZE checkbox select Explain/Explain Analyze. Explicit F5/F7/Shift+F7
commands retain fixed meanings. planOptionsChanged displays the execution warning
and updates timing availability/layout. queryDetails composes the shared native
save/edit form and updates its caller's draft only after persistence succeeds.

The four theme actions refer to shared fltk-css standard themes; query/library
widgets borrow the same stylesheet. Generic theme ownership is in the library,
while SQL/result/icon overlays and workspace preferences remain in Penthario.

The unused importWorkspace declaration is removed with the legacy INI UI/parser.
The current workspace persistence and recovery contracts are unchanged.
