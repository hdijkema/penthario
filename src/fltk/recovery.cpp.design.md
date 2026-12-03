# Atomic background SQL recovery

The GUI copies its workspace every five seconds. The worker serializes and writes
only changed envelopes, bounded to 64 MiB and 8 MiB per SQL tab. Oversized or
NUL-containing text is reported without replacing a valid recovery generation. Before replacing settings.json.recovery,
it atomically writes a validated old envelope to .recovery.previous. Temporary
files left by a process crash do not participate in restore. writeFile preserves
the old destination on failed publication.

Each envelope contains version 1, the baseline settings file timestamp (or missing)
and the workspace. A normal save drains outstanding work before replacing settings (reporting a
recovery failure without blocking independent normal-workspace publication),
thereby invalidating older checkpoints. The timestamp is local filesystem identity,
not a portable synchronization protocol. Multiple processes must not share one
settings path. Memory snapshots contain SQL, profiles and workspace metadata but
exclude credentials and database results. Worker IO never accesses FLTK/libpq.

Verification covers coalescing, previous-generation fallback, rejected corruption,
stale baselines, failed publication and isolated forced termination/restart.

Native clock baseline conversion now uses the private recovery_stamp.h formatter
instead of std::to_string, which is ambiguous for libc++'s 128-bit file-clock rep.
Raw ticks retain their original units/precision and version-1 decimal spelling;
there is no narrowing cast or checkpoint/schema migration. Real existing-settings
restore/stale-baseline tests complement the standalone integer contracts.
