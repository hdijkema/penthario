# Application version and entry point

The development/release base is Penthario 0.4.10, following tagged 0.4.9.
This increment defaults macOS packages to explicit ad-hoc signing without
requiring an Apple Developer ID; the signed/notarized mode remains opt-in.
PGADM_RELEASE_VERSION can supply a validated major.minor.patch for release builds.
project() supplies the same version to native executable metadata, About and
packaging through cmake/FltkApplication.cmake. This file owns no runtime state.
