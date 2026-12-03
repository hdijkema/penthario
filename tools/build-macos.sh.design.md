# Native macOS build wrapper

Require Darwin/arm64 and a valid optional numeric version, configure/build/test
the CMake app, then invoke the Python packager. Signing identity, notary profile
and optional file-based keychain path are separately quoted arguments taken from
PENTHARIO_* environment values. Empty keychain input remains absent for ad-hoc
or default-keychain use. The packager validates consistent signing configuration.

The regression test executes this actual wrapper with fake uname/brew/cmake/ctest/
python3 tools and verifies argument boundaries, including spaces, without building
or contacting Apple. bash -n checks native shell syntax separately.

Resolve the PostgreSQL SDK/tools with brew --prefix libpq, matching CI installation
and the packager notice lookup. The stub brew in the executed shell regression
rejects any other formula, so the former libpq@18 path fails the test.
