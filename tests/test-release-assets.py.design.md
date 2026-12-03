# Release assembly and offline source contracts

Existing tests stage fake release assets and mock publishing through an isolated
git repository. They do not publish to GitHub. Flatpak-specific cases verify version
validation, source paths and all staged widget libraries. CSS/dock commit pins must
match the actual CMake fallback, preventing silent use of older UI adapters.

This increment runs the two manifest cases on Windows. Full publisher scenarios
require a compatible POSIX shell/test environment and are not counted as passed
evidence here. Apple notarization is outside these release assembly fixtures.

All four widget source commits must now match direct CMake builds. This also
ensures offline packages carry the same explicit FLTK-exception grants instead
of staging pre-relicense cell/toolbar tags. No publishing is performed.

The portable workflow-trigger contract requires release: published and manual
dispatch, rejects automatic push/PR/schedule listeners, and checks action routing
into the version resolver and final attachment job. Reusable platform workflows
remain caller-driven; their manual dispatch paths are retained.
