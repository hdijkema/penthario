# Saved query storage API

QueryLibrary maps names to SQL files and keeps categories/widths in queries.json.
validate rejects paths/reserved names; existingName resolves case collisions.
save restores old SQL (or removes new SQL) on a reported metadata failure. edit
updates name/category together, never overwriting another query, and restores the
name on metadata failure. Rollback failures are explicit. Existing APIs remain.
No database session or SQL execution belongs here. See implementation limits.
