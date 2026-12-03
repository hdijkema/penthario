# SQL editor contract

SqlEditor extends native Fl_Text_Editor for SQL completion, indent/comment actions
and bounded find/replace. It borrows the attached native buffer and keeps native
undo/selection/editing commands. save_query is an optional owner-thread host action
whose owner outlives the editor. Only the context menu invokes it; standalone editors
without that callback disable Save as named query. No SQL execution/storage lives here.

run_query is a separate optional GUI-thread host callback carrying QueryAction.
The context menu disables Run selection when no selection exists. It exposes the
same five command names/shortcuts as the host without owning session policy.

javascriptArray returns owned formatted text for the current selection or, if
unselected, the entire attached buffer. It delegates escaping to core and changes
no selection, cursor, buffer or undo state. A detached editor formats empty SQL.
copyJavascriptArray calls that conversion before publishing to native clipboard 1;
it ignores detached editors and reports conversion errors in a translated dialog.
Both editor and host menus call this same GUI-thread method. Buffer ownership
remains with the host; no query execution or persistence is involved.

nameResult(position) is a GUI-thread editing action. A nonnegative position is a
UTF-8 byte index (the context-menu click); -1 uses the existing insertion point.
It resolves one statement using splitSql, prefills a translated native input
dialog, and applies one undoable buffer replacement. Cancel, no statement and
malformed SQL leave text/selection unchanged; the latter cases show an alert.
An empty/whitespace name removes real annotations; embedded line breaks are
rejected. The ordinary host modify callback handles dirty/recovery state.
