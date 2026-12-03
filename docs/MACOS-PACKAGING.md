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
signs the app ad hoc for development or with Developer ID for a configured
release. It creates a DMG, mounts it, and performs isolated startup/client-tool
checks before publishing the artifact.

The DMG includes an Applications shortcut. Drag the application there to install.
Development builds remain ad-hoc signed. Versioned CI releases require Developer
ID signing and Apple notarisation; the workflow fails before packaging when any
required secret is missing, rather than publishing an unsigned release DMG.
It signs the app's Mach-O files with the hardened runtime and secure timestamps,
signs the DMG, submits it to Apple's notary service, staples the ticket and
validates it before the mounted-image smoke checks.

Configure these repository Actions secrets before creating a versioned release:
encode the exported `.p12` as one base64 line (for example,
`base64 -i DeveloperID.p12 | tr -d '\n'`) for the first secret.

- `APPLE_DEVELOPER_ID_P12_BASE64`: base64-encoded Developer ID Application
  certificate export (`.p12`).
- `APPLE_DEVELOPER_ID_P12_PASSWORD`: password used when exporting the `.p12`.
- `APPLE_DEVELOPER_ID_APPLICATION`: exact codesigning identity name, including
  the team ID in parentheses.
- `APPLE_ID`: Apple Account email for notarization.
- `APPLE_APP_SPECIFIC_PASSWORD`: app-specific password for that Apple Account.
- `APPLE_TEAM_ID`: 10-character Apple Developer Team ID.

The workflow imports the certificate into an ephemeral runner keychain, stores
notarization credentials in that keychain, and removes the keychain and exported
certificate after packaging. Both the profile name and keychain path travel through
`PENTHARIO_NOTARY_PROFILE` / `PENTHARIO_NOTARY_KEYCHAIN` to the build wrapper and
`--notary-profile` / `--notary-keychain` in the packager. Submission explicitly
passes that keychain to `notarytool`; a profile in a file-based keychain is not
found by default data-protection-keychain lookup. CLI values override environment
values; an empty keychain preserves the native default for local configurations.
Do not commit certificate files or passwords.
Unsigned/ad-hoc package checks do not require these secrets and are not suitable
for public release distribution.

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
These checks do not run Apple signing/notarization. A clean signed macOS CI run
and real Gatekeeper installation remain required before qualifying this release.

## Homebrew formula resolution

Installation, `brew --prefix` during CMake configuration and dependency-notice
collection all use `libpq`. There is no assumption that a versioned `libpq@18`
formula exists. The workflow logs pg_config/pg_dump versions before signing;
About reports the actually loaded client. The Homebrew package and its transitive
libraries are resolved at build time, rather than pinned to the Windows client
version. The installed package must provide all five bundled PostgreSQL tools.
