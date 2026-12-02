# Native result table behavior

append merges retained batches and rebuilds visual title/header/data/status rows.
Typed cells use fltk-cell text/number/hex/boolean renderers; database results remain
read-only. Header grips extend native hit targets without widening painted borders.

Right press opens a native translated menu for Select all, Copy selection, Copy all,
CSV and Excel. Empty actions are disabled. The host export callback preserves the
existing snapshot/export worker path; it never re-executes SQL. Ctrl+A/C perform
the same selection/copy operations. Menu cancel preserves data and selection.
selectionText skips title/status rows, preserves exact numbers/NULL and quotes
embedded tabs/newlines. copyText retains the existing complete-result representation.

Native UI tests use the real popup shortcut for Select all and inspect returned
TSV without invoking OS clipboard commands; core CSV/XLSX tests qualify export.
