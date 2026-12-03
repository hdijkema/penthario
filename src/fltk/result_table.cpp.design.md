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
# Local exploration

rebuild filters folded cell text and stable-sorts per-section row indices. Exact
finite numerics normalize decimal/scientific text instead of losing precision in
double; infinities/NaN have explicit ordering, with textual fallback only for
unrecognized numeric text. NULL sorts before non-NULL
ascending. Filtering folds ASCII case; it is not Unicode collation. A changed
view clears selection/find coordinates rather than reusing stale row positions.

The context menu captures the clicked column before its popup loop. Search walks
visible data cells only, selects one match and scrolls it into view. Retained
batches/export remain untouched. copyText uses visible order. Status keeps total
server row counts and clipping visible even during local exploration. An empty
table paints a translated connect/run hint.

## Native wheel movement

Vertical wheel units advance whole current-height rows according to the read-only
Windows wheel-lines preference, including zero/disabled and page mode. Other
platforms use three rows per unit. Double arithmetic preserves multi-unit input
without integer overflow before native scrollbar clamping; its normal callback
updates row/viewport state. Horizontal wheel and scrollbar arrow/drag behavior
remain native. Selected cells and retained rows do not change. Native UI tests
exercise current system settings, reversal, large deltas, boundaries and selection.

Its late result context menu uses the active fltk-css native menu defaults.
This changes measured popup gutters/appearance, not result scope, copying or
execution. The wheel policy remains local ResultTable behavior, independent of CSS.

Late native menus receive shared CSS defaults after item population so internal
row padding participates in native hover, measurement and hit testing.

The GUI status row and copied status summary translate row-count/timing/clipping
fragments in the active locale. Server command tags and retained cell values stay
unchanged. CSV/XLSX data publishing remains in the core export layer.
