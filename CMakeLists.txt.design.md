# Application version and entry point

The development/release base is Penthario 0.4.12. This increment adds result-name
editing from the SQL context menu, clearer execution scope hints and alpha-free
About logo rendering. Ad-hoc signing remains the default; Developer ID remains opt-in.
PGADM_RELEASE_VERSION can supply a validated major.minor.patch for release builds.
project() supplies the same version to native executable metadata, About and
packaging through cmake/FltkApplication.cmake. This file owns no runtime state.
