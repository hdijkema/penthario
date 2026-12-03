# Portable macOS packaging regression tests

Seventeen cases cover dependency audit, notice placement, signing command policy,
custom/default keychains, failed-submit propagation and CLI/environment overrides.
The workflow export binding is checked directly. The real build-macos.sh is executed
with fake tools so profile/keychain arguments with spaces reach the packager intact.

On Windows the fixture can discover Bash alongside Git. It prepends its temporary
tools inside Bash after Git's PATH initialization. Stub files use explicit LF bytes.
The shell fixture has a 15-second deadline and creates only temporary files.
Without Bash that specific test is explicitly skipped; the current Windows run
passes all 17 without skips. Signing/notarytool are mocked and never access keys,
Apple accounts, developer services or an actual macOS keychain.

A fifteenth case checks the workflow libpq installation/version reporting and
executes notice collection with fake Homebrew dependency/prefix output and real
temporary license files. The existing actual shell-wrapper fixture now rejects
any brew --prefix argument other than libpq. All data/tools remain synthetic.

Signing-mode regressions execute the actual selection script with temporary
GITHUB_ENV/summary files: absent/ad-hoc mode clears stale synthetic credentials,
developer-id stays explicit and unknown input fails. The workflow contract checks
both default declarations, caller binding and the Developer-ID-only secret guard.
The shared Bash discovery helper serves both executed shell fixtures.
