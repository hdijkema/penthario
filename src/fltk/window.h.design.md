# Application and query-tab ownership

Window owns query tabs, settings, theme, library/history trees and worker lifetimes.
Each QueryTab owns text buffers and session; native groups own child widgets.
It drains immutable session events on the GUI thread. Result export and named-query
save callbacks route back to Window; editors/results never own storage policy.

openNamed creates a new tab by default, without executing SQL. Copy-to-current
retains its profile/database/name and source binding, confirms dirty text and rejects
a busy session. libraryMenu uses the selected clicked entry; libraryAction retains
the existing rename/category/delete confirmations. No category-row action executes.
