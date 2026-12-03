---
title: macOS packaging
description: "Install and package the Apple Silicon macOS DMG for penthario, including signing and validation notes."
---

# macOS packaging

The native workflow builds an Apple Silicon arm64 application for macOS 15 or
newer. Intel/universal builds are not configured. Homebrew supplies the `libpq` formula,
Ninja and dylibbundler.

`tools/build-macos.sh` builds Release, runs native tests and invokes
`tools/package-macos.py`. The packager stages penthario.app, PostgreSQL client
tools, notices and dependent dylibs; rewrites dependencies into the bundle;
audits executable/library imports and rejects external development paths; then
signs the app ad hoc by default, or with Developer ID when explicitly selected. It creates a DMG, mounts it, and performs isolated startup/client-tool
checks before publishing the artifact.

The DMG includes an Applications shortcut. Drag the application there to install.
Both development and versioned CI packages default to **ad-hoc signing**, without
Apple notarization or an Apple Developer ID account. The selected mode appears
in the workflow summary and packaging report. Ad-hoc DMGs include `Read me - macOS.txt`
explaining that status and linking to [Apple's opening guidance](https://support.apple.com/en-us/102445).
macOS can block first launch; this package never disables system security settings.

The main workflow selects a manual `macos_signing` input first, then the optional
repository variable `MACOS_SIGNING_MODE`, then `ad-hoc`. The standalone macOS
workflow has a `signing` choice with the same default. `tools/select-macos-signing.sh`
clears identity/notary environment values for ad-hoc mode and rejects unknown modes.
Only explicit `developer-id` mode runs the credential import/notarization step.
There is no silent fallback if that selected mode lacks credentials.

For **optional Developer ID mode**, configure the following repository Actions
secrets. Encode the exported `.p12` as one base64 line (for example,
`base64 -i DeveloperID.p12 | tr -d '\n'`) for the first secret. That mode uses the
hardened runtime/timestamps, signs the DMG, submits it to Apple's notary service
and staples/validates the resulting ticket.

- `APPLE_DEVELOPER_ID_P12_BASE64`: base64-encoded Developer ID Application
  certificate export (`.p12`).
- `APPLE_DEVELOPER_ID_P12_PASSWORD`: password used when exporting the `.p12`.
- `APPLE_DEVELOPER_ID_APPLICATION`: exact codesigning identity name, including
  the team ID in parentheses.
- `APPLE_ID`: Apple Account email for notarization.
- `APPLE_APP_SPECIFIC_PASSWORD`: app-specific password for that Apple Account.
- `APPLE_TEAM_ID`: 10-character Apple Developer Team ID.

In Developer ID mode, the workflow imports the certificate into an ephemeral runner keychain, stores
notarization credentials in that keychain, and removes the keychain and exported
certificate after packaging. Both the profile name and keychain path travel through
`PENTHARIO_NOTARY_PROFILE` / `PENTHARIO_NOTARY_KEYCHAIN` to the build wrapper and
`--notary-profile` / `--notary-keychain` in the packager. Submission explicitly
passes that keychain to `notarytool`; a profile in a file-based keychain is not
found by default data-protection-keychain lookup. CLI values override environment
values; an empty keychain preserves the native default for local configurations.
Do not commit certificate files or passwords.
Ad-hoc packages do not require these secrets and make no Apple-verified developer
or notarization claim.

Dependency-audit tests run on Windows too, but actual bundle relocation, signing,
DMG mounting and native GUI behavior require macOS. On 26 November 2026, Hans
reported that the macOS build worked out of the box on his MacBook Air M1.
This confirms a real-device check on Apple Silicon; the exact application and
macOS versions and individual feature checks were not recorded. See the
[validation report](VALIDATION.md) for the evidence and remaining limits.

## Keychain correction validation: 2 December 2026

All 14 portable packaging tests pass on Windows/Python 3.10, including the actual
Bash wrapper with synthetic tools, spaced argument paths, CLI/environment routing,
workflow export binding and failed-submit behavior. Bash syntax and actionlint pass.
These checks do not run Apple signing/notarization. Actual macOS execution and
Gatekeeper installation need separate qualification for the selected signing mode.

## Homebrew formula resolution

Installation, `brew --prefix` during CMake configuration and dependency-notice
collection all use `libpq`. There is no assumption that a versioned `libpq@18`
formula exists. The workflow logs pg_config/pg_dump versions before signing;
About reports the actually loaded client. The Homebrew package and its transitive
libraries are resolved at build time, rather than pinned to the Windows client
version. The installed package must provide all five bundled PostgreSQL tools.

## Native pipeline check: 3 December 2026

After the recovery-clock fix at 8b8e523, Hans reported the manual macOS workflow
from main green. That workflow includes native compilation/tests, dependency and
signature checks, mounted-DMG smoke checks and artifact upload. GitHub Actions metadata confirms [manual run 47132894189](https://github.com/hdijkema/penthario/actions/runs/47132894189) completed
successfully at 8b8e523. The underlying run logs were not re-read here. This is hosted-build evidence,
not Apple notarization or a fresh physical-device/Gatekeeper installation test.
