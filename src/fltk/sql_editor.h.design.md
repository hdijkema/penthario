# SQL editor contract

SqlEditor extends native Fl_Text_Editor for SQL completion, indent/comment actions
and bounded find/replace. It borrows the attached native buffer and keeps native
undo/selection/editing commands. save_query is an optional owner-thread host action
whose owner outlives the editor. Only the context menu invokes it; standalone editors
without that callback disable Save as named query. No SQL execution/storage lives here.

run_query is a separate optional GUI-thread host callback carrying QueryAction.
The context menu disables Run selection when no selection exists. It exposes the
same five command names/shortcuts as the host without owning session policy.
