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
