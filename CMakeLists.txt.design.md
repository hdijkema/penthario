# Application version and entry point

The development/release base is Penthario 0.4.8, following published tag 0.4.6 and unreleased 0.4.7 work.
PGADM_RELEASE_VERSION can supply a validated major.minor.patch for release builds.
project() supplies the same version to native executable metadata, About and
packaging through cmake/FltkApplication.cmake. This file owns no runtime state.
