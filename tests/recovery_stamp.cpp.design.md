# Native recovery timestamp regression

The standalone C++17 test needs only standard headers and the private formatter.
It checks the actual filesystem clock representation and exact historical signed
64-bit extrema. Where __int128 is supported, it also checks positive/negative
values beyond 64-bit range, adjacent wide ticks and both signed 128-bit extrema.
The output states whether wide cases were enabled; 64-bit execution is not counted
as 128-bit runtime qualification.

CMake runs the test in every native core build. The macOS workflow compiles and
executes it before dependency installation, using Xcode's actual libc++ and clock
representation. PGADM_TEST_INT128 enables syntax qualification explicitly with a
Clang front end on Windows; that route compiles rather than executes the cases.
The test owns no files, settings, credentials or application windows.
