# Core and disposable PostgreSQL contracts

Headless cases use temporary files for quoting, SQL splitting/scope, Unicode error
positions, libraries and atomic persistence. Recovery cases verify the latest
checkpoint, previous-copy fallback, stale-baseline rejection, preserved corruption
and IO failure reporting. No normal user settings or credentials are read.

Server cases run only when the isolated runner provides a port and owned data
directory. They verify the actual data_directory before mutations. Readiness cases
add failed-transaction/Rollback transitions and a structured second-statement
SQLSTATE/UTF-8 position diagnostic. Existing cancellation, independent sessions,
rollback-safe Explain, exports, administration and backup/restore remain covered.

Storage cases cover combined name/category editing with retained SQL/widths and
case-insensitive collision rejection. On Windows, a real metadata sharing lock
permits reads while denying replacement; save/edit must report failure and restore
original SQL/name. This lock test is platform-specific, not POSIX validation.
