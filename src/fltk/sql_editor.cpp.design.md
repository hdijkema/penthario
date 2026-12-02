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
