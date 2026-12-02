# Saved-query and local search workflows

refreshLibrary rebuilds mapped query/history leaves and category groups from host
state. libraryMenu uses a native translated popup for copy-to-current, open-new,
rename/category and delete. The clicked leaf is selected by ContextTree. Menu cancel
is inert; deletion retains its explicit confirmation and keeps open editor buffers.
libraryAction changes only local named query files/metadata and refreshes the map.
Search/replace remains a local editor workflow; its modal now receives the current
host theme before show, independently of when the main window was themed.
