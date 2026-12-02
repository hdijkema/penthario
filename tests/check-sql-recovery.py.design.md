# Forced application termination test

This Python harness owns a temporary directory and a native UI-test child. The
write probe uses the real Window timer/background writer to checkpoint two unsaved
Unicode tabs. After the publication marker, the parent kills only that subprocess;
normal save and destructors cannot participate. A fresh read probe checks active
tab/cursor/dirty state and that no session or SQL execution was restored.

Bounded deadlines and finally cleanup prevent orphaned test processes. No user's
workspace, connection profile, database, clipboard or normal application is used.
CTest runs the test with the native UI-test executable and an available display.
