# Native application build and test dependencies

This build composes one FLTK SDK and explicit local or installed widget targets,
PostgreSQL/core dependencies, the embedded theme/catalog and native application/tests.
Development source paths can select the sibling widget repositories. Normal test
work uses isolated source directories/prefixes and local dependency sources.

The readable translation JSON is now a CMAKE_CONFIGURE_DEPENDS input, so editing
translations regenerates ui_catalog.h in existing Qt Creator/build directories.
The former file(READ) alone left existing builds with stale message values.

Native styling now requires 0.1.4 and docking 0.2.2 when consuming installed
packages. Fetch fallback pins the corresponding published source commits; it does
not refer to missing release tags or quietly select an older unfixed package.
Local checkout overrides remain available and are used for offline verification.
# SQL readiness additions

penthario-core includes recovery.cpp, sharing existing atomic-file and JSON code
without an additional dependency. With Python and native UI tests enabled,
fltk-sql-recovery launches the owned crash/restart fixture with a 60-second timeout.
The existing isolated PostgreSQL runner remains separate from ordinary CTest.

This increment requires CSS 0.1.5 standard themes/compound fields and dock 0.2.3
single-click gesture routing. Direct source and offline Flatpak pins must match.
App themes.h now embeds only Penthario overlays; base theme embedding belongs to
the CSS library. No extra GUI framework or preference database is introduced.

CSS 0.2.0 supplies shared ten-pixel native menu spacing; direct and Flatpak pins
match. AboutLibraries.cmake generates actual target/package version metadata.
about.cpp is part of both application and native UI tests. keychain version has
one pinned variable shared by fetch and the inventory. No new dependency.

CSS 0.3.0 supplies the exported late-menu helper and measured native popup insets.
Installed packages must provide that version; direct/Flatpak source pins agree.
All dependent source targets rebuild against the extended style contract.

The obsolete INI workspace parser is removed from the core target. All four
widget sources now pin the owner-approved FLTK-exception license commits in
direct/offline builds; cell now requires 0.1.1. Existing app licensing is retained.

Current source/installed requirements are CSS 0.3.1 (padding inside hover rows)
and dock 0.3.0 (unclipped page edges). Direct and offline full-commit pins match;
all dependent static targets rebuild with the matching headers.

CSS 0.3.2 additionally removes the default native raised-menubar inset. The
source pin matches direct and offline builds; dock remains at 0.3.0.

The headless test graph includes penthario-recovery-stamp-tests, independent of
GUI/database libraries. It qualifies the private native clock serializer and runs
wide cases on compilers supporting __int128. Existing core/UI/restart tests remain.
