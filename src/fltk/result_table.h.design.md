# Read-only result presentation API

ResultTable owns bounded retained Section batches and a visual row index; FLTK owns
its internal children. Painting delegates to fltk-cell. inspect borrows a retained
cell only during the callback; export_results is a host-owned callback that exports
the retained preview and must not run a query. selectAll changes only table selection.
selectionText returns selected data as TSV with section column names and exact
retained values; it is non-const because FLTK's selection query is non-const.
No data edits, sessions, IO or clipboard access occur in those selection methods.
