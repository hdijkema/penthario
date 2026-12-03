# Session execution and diagnostics

The worker splits SQL, streams libpq single-row results into bounded batches, and
optionally writes every row to an atomic CSV/XLSX destination. The first failed
statement stops the script. SqlError is emitted before its final result batch,
copying diagnostics while PGresult is still alive. Character positions are converted
to UTF-8 byte offsets using the actual statement submitted to libpq.

Transaction/failed-transaction atomics are refreshed after normal execution and
exception paths. Explicit host controls enqueue ordinary BEGIN/COMMIT/ROLLBACK on
the same connection. EXPLAIN rollback uses the existing transaction/savepoint
cleanup; sequence and external effects are not guaranteed to roll back.
Disposable PostgreSQL integration tests exercise errors, transaction recovery,
cancellation, independent sessions, plan cleanup and exports.

Normal completion publishes duration/cancellation/error detail separately from
the retained raw text summary. Exception-only completions keep elapsed_ms=-1.
The worker performs no translation and never reads the GUI language/catalog.
