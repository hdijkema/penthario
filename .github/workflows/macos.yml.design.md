# Apple Silicon signing/build workflow

All builds default to explicit ad-hoc signing. Only signing=developer-id requires
Apple signing/notarization secrets. In that mode the job imports an identity into an ephemeral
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

The selected signing input is validated by tools/select-macos-signing.sh before
installation. Ad-hoc clears any inherited signing/notary environment values and
skips the guarded Apple import; developer-id retains the existing strict secret
checks. The reusable and standalone defaults agree, including for nonempty versions.

A native file-clock preflight compiles and executes tests/recovery_stamp.cpp with
Xcode's compiler before installing/building dependencies. This catches unsupported
wide file-clock conversions early. It writes one executable under RUNNER_TEMP and
uses no application settings, account or signing credentials.
