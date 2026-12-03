# Administrative and export modal workflows

Private Form composition receives the concrete host Window so it can apply the
current theme before showing. Session-result forms also receive that host theme;
export progress receives a borrowed Theme reference explicitly. Callback state and
workers live until each modal loop completes. Object/profile/tool forms receive the
active theme on construction, including after a dark/light change.

Existing SQL validation, tool launch/confirmation and session worker policy remain
unchanged. Retained CSV/XLSX exports keep their cancellation/temporary-file publish
behavior and do not re-execute queries. Native SQL/server operations are not invoked
by the new interaction tests; existing core/export tests remain separate evidence.
# Transaction target state

updateTarget distinguishes failed transactions from ordinary open transactions.
The failure label explicitly directs the user to Rollback. All state queries read
worker-published atomics; no GUI-thread libpq calls are introduced.

Dialog/progress/confirmation captions and composite target/role notes resolve
translated pieces on the GUI thread. Session dialog titles are translated on each
elapsed-time update. eventText formats structured completion status without
worker locale access; PostgreSQL/tool log text remains diagnostic data.
