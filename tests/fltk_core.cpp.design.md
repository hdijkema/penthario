# Core and disposable PostgreSQL contracts

Headless cases use temporary files for quoting, SQL splitting/scope, Unicode error
positions, libraries and atomic persistence. Recovery cases verify the latest
checkpoint, previous-copy fallback, stale-baseline rejection, preserved corruption
and IO failure reporting. No normal user settings or credentials are read.

Result-name cases verify absolute comment spans across multiple statements,
CRLF, duplicate names and exclusion of annotation-like block/string/dollar-body
contents. These spans are the editing contract consumed by SqlEditor.

JavaScript-array cases verify readable escaping and exact LF-join reconstruction
for quotes, backslashes, controls/NUL, CRLF, empty/trailing lines, Unicode and dollar
bodies. Incomplete SQL can be copied; invalid UTF-8 must fail without replacement.
These are pure conversion tests, with no GUI, clipboard or server involvement.

Server cases run only when the isolated runner provides a port and owned data
directory. They verify the actual data_directory before mutations. Readiness cases
add failed-transaction/Rollback transitions and a structured second-statement
SQLSTATE/UTF-8 position diagnostic. Existing cancellation, independent sessions,
rollback-safe Explain, exports, administration and backup/restore remain covered.

Storage cases cover combined name/category editing with retained SQL/widths and
case-insensitive collision rejection. On Windows, a real metadata sharing lock
permits reads while denying replacement; save/edit must report failure and restore
original SQL/name. This lock test is platform-specific, not POSIX validation.

Legacy INI parser cases/fixture are removed with that unused feature. Current
JSON persistence, library, export and crash-recovery contracts remain tested.

An owned settings file now exercises the non-missing native file-clock baseline:
a freshly flushed checkpoint restores, while an explicit later settings timestamp
invalidates it. The fixture removes both its settings and checkpoint. The separate
recovery_stamp.cpp test covers scalar/extended integer formatting boundaries.
