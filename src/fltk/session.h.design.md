# Worker-owned PostgreSQL session

Session owns one libpq connection and one worker. GUI calls enqueue immutable
connect/execute work; poll returns bounded immutable events. No worker touches FLTK.
One request runs at a time; cancellation and destruction drain/close its resources.

SqlError carries statement index, SQLSTATE and byte position within the submitted
statement. The host maps that position back through any EXPLAIN prefix and editor
selection. Failed-transaction state is atomic and distinct from an open transaction;
the UI enables Rollback and blocks Commit until the transaction is recovered.
Finished still reports success and transaction state for existing consumers.

Event additionally carries elapsed_ms (-1 when no timed completion exists),
cancelled and detail. These immutable completion fields let the GUI translate its
status summary. text retains its original diagnostic summary for existing
consumers. No persistence/schema or worker-to-GUI threading contract changes.
