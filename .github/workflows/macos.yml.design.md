# Apple Silicon signing/build workflow

Development jobs package ad hoc. A nonempty release version requires all declared
Apple signing/notarization secrets. The job imports an identity into an ephemeral
file-based keychain, stores a named notary profile there, and exports both profile
and PENTHARIO_NOTARY_KEYCHAIN through GITHUB_ENV. The shell wrapper passes the pair
to the Python packager; notarytool submit receives the same --keychain path.

Cleanup runs after success/failure and removes the runner-owned keychain/P12.
Tests verify the workflow binding, actual shell argument forwarding with spaces,
CLI/environment routing and failed-submit propagation. Actual Developer ID, Apple
service and Gatekeeper behavior require a real macOS CI run; actionlint is a
syntax/interface check only. No signing keys are accessed by local tests.

Install the available Homebrew libpq formula and log pg_config/pg_dump versions.
Build prefix discovery and notice collection use the same formula name. This
removes the unavailable libpq@18 dependency before compilation/signing begins.
