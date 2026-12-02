# Native query/result interaction follow-up

Status: 2026-12-02, Windows/FLTK 1.4.5.

- Results: native context menu for Select all, selected/all copying and retained
  CSV/Excel export; Ctrl+A/C share the same selection behavior.
- SQL editor: translated native Cut/Copy/Paste/Select all and Save as named query.
- Saved-query leaves: double-click opens one new query; right-click also supports
  copy to current, open new, rename/category and delete. Copy preserves current
  target/name, confirms unsaved edits and refuses a busy session. No action runs SQL.
- New application dialogs receive the active theme, including search/profile/tool/
  session/export/object/detail forms. Native common dialogs follow the shared palette.
- Translation JSON changes regenerate the embedded catalog in incremental builds.

## Native tabs and checkboxes

The result widget is fltk_dock::Tabs, derived from real Fl_Tabs. FLTK 1.4's wheel
clamp can make tab_offset positive when all tabs already fit. The shared wrapper
keeps that strip at zero and retains native overflow behavior for crowded strips.
FLTK also stores tab drag/forwarding state in function-static variables shared by
nested Fl_Tabs. Per-instance body forwarding through native Fl_Group prevents those
states from swallowing content mouse releases. Actual native checkbox clicks are
qualified in the shared docking and application fixtures.

## Make or Reuse Open Source decision

Reuse native FLTK menus/editing/table selection and existing CSV/XLSX/library
workflows. Extend the shared fltk-dock adapter at the precise native event boundary;
do not replace tabs or introduce an application-specific checkbox. Keep database,
file naming, dirty confirmation and export policy inside Penthario. No new external
component or license dependency is introduced.

## Verification scope

The isolated native suite exercises actual menu shortcuts/cancellation, saved-query
copy/double-click, exact retained numeric text and theme changes. Core CSV/XLSX and
translation checks remain separate. Live database execution, OS clipboard interop,
all platform accessibility and the full physical-input/DPI matrix are not qualified
by this fixture. Tests never read the user's settings, query files or credentials.

## Qualified builds

Windows/MSVC Release native application/core/translation/XLSX tests pass 4/4.
The shared docking source and installed-consumer contracts pass 1/1 each. Current
source builds use local matching FLTK/component checkouts with network dependency
fetch disabled. Package discovery requires CSS 0.1.4 and dock 0.2.2; remote fallback
commits are pinned so fresh builds receive these native event fixes too.
The test executable and application are under build/interaction/Release locally.
The production application was built but not launched against user data.
