# macOS deployment and notarization contract

package stages an Apple Silicon app, bundled PostgreSQL tools/notices and native
libraries, rewrites/audits dependencies, signs code, builds a DMG and verifies the
mounted app before copying the artifact to dist. Failures stop publication.

Identity/profile must be configured together. An optional custom notary keychain
requires that pair. main(argv) accepts CLI values or PENTHARIO_* defaults and converts
an empty keychain string to None. Explicit CLI values override the environment.
notarize_image forwards a custom Path as --keychain together with --keychain-profile;
absence preserves native default-keychain lookup. The argument-list run helper
preserves spaces and stops on an unsuccessful submission before stapling.

The helper and routing tests simulate signing/service subprocesses. Existing real
dependency/notice checks and actual shell-wrapper forwarding also run on Windows.
No local test establishes Apple acceptance, Gatekeeper or mounted DMG behavior.
Python 3.10 or later is required; the macOS CI job configures Python 3.12.

copy_homebrew_notices queries dependencies and prefixes of the installed libpq
formula and copies recognized root license/copyright notices into its existing
destination. Failed Homebrew lookup stops packaging. Temporary fixture formula
prefixes qualify the copy independently of Mach-O/signing tools.

Both modes retain code/dependency verification. Packaging writes signing-mode.txt
into the reports and copies the maintained ad-hoc README into the DMG root when
no identity is selected. Apple submission/stapling remains conditional on identity;
the ad-hoc package does not claim notarization or change Gatekeeper settings.
