# Built dependency metadata

CMake configures this template into a private header. LibraryInfo is a compact
borrowed view of static strings: name, configured version, license label and two
HTTPS destinations. builtLibraries covers widget libraries, keychain, XLSX and
its zlib. about.cpp adds FLTK/JSON header versions, loaded libpq and icon attribution.

The template owns the display license/homepage references; the separate existing
packaged notices retain full license texts, including bundled/transitive code.
Unknown installed versions are displayed explicitly. This is not a public SDK or
an inventory of the connected server's software. Generated files need no design.

The four widget rows now identify LGPL-2.0 plus FLTK exception, backed by their
matching current source pins and copied full license grants. Other dependencies
and the application retain their own licenses.
