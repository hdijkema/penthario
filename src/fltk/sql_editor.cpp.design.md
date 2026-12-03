# Native SQL editing and context actions

Existing SQL editing helpers operate on byte-preserving native text buffers and
retain FLTK undo behavior. Right press now composes a native translated menu: Cut,
Copy, Paste, Select all and Save as named query. Cut/Copy require a selection; host
saving requires the callback. Editing delegates to FLTK kf_* functions. Opening or
cancelling the menu retains the existing selection, buffer and undo history.
The Save action delegates persistence/naming/category validation to Window.

Native tests choose the actual localized Save popup item with Ctrl+Shift+S through
a test-owned callback, then cancel a second menu. No clipboard commands run in tests.
# Explicit execution actions

The native context menu dispatches Statement/Selection/Script/Explain/ExplainAnalyze
through the optional run_query callback. F5, Shift+F5, Ctrl+F5, F7 and Shift+F7 match
the host menu. Selecting/dismissing actions preserves normal editing/undo state;
execution scope is resolved by core, not by the context menu.

## Copy SQL as JavaScript

Copy as JavaScript array sits beside Copy in the context menu and stays available
without a selection. javascriptArray reads the selected text or entire borrowed
buffer, frees the native text copy, and delegates to sqlJavascriptArray. The host
Edit menu calls the same copyJavascriptArray publication method. Conversion must
succeed before Fl::copy writes clipboard 1; a translated alert reports failures.
No selection means the entire script, independently of the cursor statement or
execution options. Tests verify partial-line Unicode selection, whole-buffer
fallback and preserved cursor/selection/text without changing the OS clipboard.

Late editor context menus call FLTK_Css::apply_menu_defaults after construction,
so active menu fonts/colors and real popup insets match the main dropdowns.
CSS styling does not change labels, native shortcuts, action indices, selection
or undo behavior.

Late native menus receive shared CSS defaults after item population so internal
row padding participates in native hover, measurement and hit testing.

## Result names

The localized Set result name context command passes the clicked text position
to nameResult, leaving the caret/selection untouched when the menu is cancelled
or another command is chosen. nameResult consumes splitSql's recognized comment
ranges, never a regex search over arbitrary SQL. Duplicate leading names collapse
to one on rename, or all disappear on removal. Unrelated comments and SQL remain
byte-identical. New annotations use a separate line, preserving CRLF when present
and handling multiple statements on one source line. Names are trimmed at their
horizontal edges and cannot contain line breaks. No change or Cancel adds no edit.

One contiguous native buffer replacement preserves atomic Undo and translates
the original caret/selection positions; insertion at a selection/caret boundary
keeps that position on the original SQL. The host's existing modify callback
marks the query dirty and feeds recovery. This action neither saves a named query
in the library nor executes SQL. Native tests exercise the real prompt, translated
popup mnemonic, cancellation, Unicode, duplicate metadata, CRLF and Undo.
