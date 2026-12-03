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
# Readiness interaction coverage

Context-menu shortcuts dispatch each of the five execution actions once through
the real native popup loop. Isolated result tests exercise exact numeric ordering,
local filter/view versus retained export separation, repeated find and hidden rows.
The recovery probe uses actual Window construction/timer/writer and is terminated
by check-sql-recovery.py before normal save; restart verifies Unicode, cursor,
active tab and absence of live sessions. Existing theme/dock/menu tests remain.

--workflow-integration is separate from ordinary CTest. The owned PostgreSQL runner
sets an explicit port/data directory; the probe verifies SHOW data_directory before
any writes. It exercises host execution scope despite selection/plan page, plan
rollback, transaction controls preserving results, failed-state controls and exact
Unicode/EXPLAIN error navigation including refusal after editor changes.

Saved-query form cases exercise native controls for cancel, invalid names,
literal category choices, typed new categories, direct Ctrl+S, case collisions,
explicit replacement and combined rename/category with preserved SQL/open bindings.
Fixture tabs are explicitly selected before closing. query-save-form.png records
the real form. Plan cases verify editable ANALYZE, an inline warning and contextual
Play on the owned PostgreSQL fixture, including rollback of its actual UPDATE.

The native input follow-up checks exactly one press/release after child input
for query and result tabs, and current-system row/page wheel behavior with large
and reversed deltas, bounds, horizontal input and preserved selection. Form cases
render each standard theme and its real opened dropdown, asserting CSS frame
ownership and alignment. All inputs target owned fixtures; OS settings are read,
never changed. These do not establish macOS/Linux behavior or full accessibility.

The form/theme matrix is rendered in Dutch. A stored category named Category
must remain literal even while the caption becomes Categorie, preventing accidental
renaming of user data through menu localization.

The JavaScript-copy fixture reads whole-buffer and partial-line Unicode selections
through an actual SqlEditor, verifies preserved text/cursor/selection, and checks
the English/Dutch Edit entries. Existing native context shortcuts still dispatch
their original host actions after adding the copy item. The fixture never writes
the system clipboard; publication uses the existing native Fl::copy mechanism.

The About fixture exercises the native two-tab dialog in classic, office, light and dark.
It checks the existing homepage, actual generated dependency/version pairs and
both hyperlinks per library, plus loaded-libpq/JSON entries and themed surfaces.
Rendered application/library-tab captures are retained; links are inspected without opening
a browser. All state belongs to the synthetic test workspace.

aboutLogoSnapshot checks the actual application-page pixels: sufficient blue and
turquoise artwork, corners matching the themed background, plus a three-channel
RGB image at logical 112-pixel dimensions. This guards against a missing logo and
accidental reintroduction of display-driver alpha transfers, without changing
system display settings. These local native tests do not establish Windows Server
2019 or RDP behavior.

About now asserts that native active tabs share their neutral page surface.
Tree selection captures verify the actual light-theme native foreground is white
on blue. The native SQL popup is captured before a translated command is chosen,
proving the real app uses the measured menu gutter without changing command paths.

The localized SQL-context snapshot includes a synthetic hover at the right row
edge before the save shortcut. Shared CSS tests assert both padded edge pixels;
this application fixture checks menu dispatch and captures the integration.

Light/dark menubar composites draw the owned root plus its separately owned
native menu/title windows. Timed Escape closes only the synthetic menu; native
CSS contracts measure the join and test command activation in all four themes.

The translation regression formats structured completions in en/nl/de, asserting
localized success/cancel/failure/transaction status, retained timing and unchanged
server diagnostic identifiers. It also checks Dutch dynamic target/catalog/search
messages, then restores English for following fixture scenarios.

resultNames exercises actual native result-name input dialogs with synthetic SQL:
Unicode insertion in the clicked statement, distant caret/selection preservation,
single Undo, CRLF rename/prefill, Cancel, duplicate-name removal retaining strings
and comments, inline statements and insertion at the caret boundary. A native
Dutch context-menu mnemonic reaches the same command; existing execution shortcut
tests ensure the added menu item does not shift command dispatch. No SQL, native
clipboard or user files are involved.
