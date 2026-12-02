# Review: local macOS signing/notarization changes

Current status: keychain routing is corrected in source; real macOS signing/service validation remains open.

Reviewed 2026-12-02 against Penthario HEAD 7e694bb. Scope: the local unstaged
macOS workflow/build/package/tests/documentation changes identified by Hans as
Copilot work. No newer origin/main commit was found by fetch. This review does
not claim to identify authorship from the local working tree.

## Original finding: P1 - the notary profile was read from the wrong keychain

.github/workflows/macos.yml stores penthario-notarization in the temporary
file-based keychain using store-credentials --keychain. It exports only the
profile name. tools/build-macos.sh forwards only that profile name, and
notarize_image in tools/package-macos.py submits without --keychain.

Apple TN3147 specifies that notarytool uses the data-protection keychain unless
a file-based keychain is specified explicitly. Changing the security search list
does not supply the missing notarytool option. On a clean runner the stored
profile therefore cannot be found by submit, blocking signed versioned packaging.

Thread the temporary keychain path through GITHUB_ENV, build-macos.sh and a
--notary-keychain packager argument, then supply --keychain to notarytool submit
and any log/status requests. An alternative is to store credentials in the same
default keychain used by submit, with a matching cleanup policy.

Primary reference: [Apple TN3147, Save credentials in the keychain](https://developer.apple.com/documentation/technotes/tn3147-migrating-to-the-latest-notarization-tool#Save-credentials-in-the-keychain).
The [Electron notarize implementation](https://github.com/electron/notarize/blob/main/src/notarytool.ts)
also passes an explicit --keychain with a custom keychain/profile pair.

## Validation and remaining evidence

All 9 existing packaging helper tests pass on Windows/Python 3.10. The new signing
checks mock subprocess calls and currently encode the missing-keychain submit
command as their expectation; they do not prove credential lookup, Developer ID
signing, notarization or Gatekeeper acceptance. A clean macOS CI run is required.
The separation of ad-hoc development signing and mandatory signed versioned
releases is explicit and matches the updated docs. The release version resolver
leaves ordinary push/PR builds unversioned, so this condition does not require
Apple credentials for all development builds.

Optional improvement: capture Apple's submission ID/status and download the
notary log into the existing reports directory, especially on failure. Current
helper-command assertions do not cover the complete workflow/environment chain.
This is a diagnostic/test coverage recommendation, not a second confirmed blocker.

Copilot source/workflow files were left unchanged by this review. Their pending
changes are separate from the native Windows UI interaction implementation.

An additional release-asset publisher test attempt could not execute its Bash
subprocesses in the current Windows/Python environment (WinError 2: bash missing
from PATH). It is not counted as passed evidence for release publishing.

## Resolution: 2 December 2026

The user authorized the fix. The workflow now exports the file-based keychain path;
the shell forwards it without splitting spaces; CLI/environment parsing retains it;
notarytool submit explicitly uses it. Fourteen tests pass without skips, including
real wrapper execution with synthetic tools and failure/override cases. The source
finding is resolved. Actual Apple notarization remains pending a macOS CI run.
