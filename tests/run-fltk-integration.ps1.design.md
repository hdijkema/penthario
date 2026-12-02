# Owned PostgreSQL integration runner

Creates a uniquely named fixture under the explicit build directory, initializes
its own cluster, and starts it on a temporary loopback port. It clears/restores
ambient PostgreSQL credentials/options and supplies an empty private passfile.
The core test verifies data_directory ownership before mutation. When the native
UI-test executable is available, --workflow-integration repeats that guard and
tests actual Window execution/transaction/diagnostic paths on the same cluster.

The workflow covers current statement versus selection/script/plan-page scope,
Explain/Analyze cleanup, preserved results across transaction control, blocked
Commit after failure, Rollback, and Unicode/stale error navigation. finally stops
only this fixture's server and restores the caller's environment. No existing
cluster, normal app window, settings file or user password entry participates.
