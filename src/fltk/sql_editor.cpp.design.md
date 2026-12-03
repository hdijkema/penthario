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
Labels, native shortcuts, action indices, selection and undo state are unchanged.

Late native menus receive shared CSS defaults after item population so internal
row padding participates in native hover, measurement and hit testing.
