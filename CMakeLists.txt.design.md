# Application version and entry point

The development/release base is Penthario 0.4.11, following tagged 0.4.10.
This increment includes lossless native recovery-clock formatting and its macOS
preflight. Ad-hoc signing remains the default; Developer ID remains opt-in.
PGADM_RELEASE_VERSION can supply a validated major.minor.patch for release builds.
project() supplies the same version to native executable metadata, About and
packaging through cmake/FltkApplication.cmake. This file owns no runtime state.
