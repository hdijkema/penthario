# Dependency inventory at configure time

pgadm_library_version resolves aliases to configured library targets. Source
builds read their actual directory PROJECT_VERSION (or VERSION for libxlsxwriter);
installed targets use the package's reported version. Missing metadata is shown
as not reported, never replaced with an assumed release pin. Validate embedded
version strings before configuring generated/libraries.h from its source template.

The header holds only immutable display metadata. JSON/FLTK versions come from
compiled headers; libpq is queried at runtime without connecting. keychain has no
configured project version and uses the same pinned version variable as its fetch.
No network, user files, secrets or database access is needed for About.
