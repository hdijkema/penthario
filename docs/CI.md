---
title: GitHub Actions and releases
description: "How penthario builds Windows, Linux and macOS packages with GitHub Actions and publishes versioned releases."
---

# GitHub Actions and releases

The main `.github/workflows/build.yml` builds the native FLTK application in
Release mode. Windows uses MSVC, Debian uses GCC, and macOS uses Apple Clang.
Native build dependencies and the first source-release order are in
[DEPENDENCIES.md](DEPENDENCIES.md). Clean application builds use the published, qualified CSS 0.3.2/dock 0.3.0 source commits and the matching licensed cell/toolbar source commits.
Direct and offline Flatpak source pins agree; see the dependency guide.
A local source override can
hide a missing remote tag; it does not establish that a hosted build can fetch it.

## Jobs

- Windows x64: fetch PostgreSQL 18, build/test, stage the portable app with native
  dependencies and MSVC runtime, verify isolated startup, build an Inno Setup
  installer and exercise install/uninstall under a private test identity.
- Debian 12/13, amd64/ARM64: install native development dependencies, build/test
  under Xvfb with C.UTF-8, verify startup in three languages and create DEBs.
- Flatpak x86_64: Freedesktop 26.08 SDK/runtime, offline source dependencies,
  X11 FLTK and Secret Service, packaged PostgreSQL 18 tools. Direct flatpak-builder
  commands create and smoke-test the bundle.
- macOS Apple Silicon: Homebrew libpq and dylibbundler, native arm64 Release,
  tests, dependency audit, ad-hoc signing and a mounted-DMG startup check. Apple
  credentials are needed only for explicit developer-id mode; both development
  and versioned builds default to ad-hoc. See [macOS packaging](MACOS-PACKAGING.md).

Actions run the fast core, translation and XLSX tests, plus package/startup checks.
Interactive UI tests are reserved for local testing:
`PGADM_FLTK_UI_TESTS=OFF` avoids building and running them in Windows, Debian and
macOS jobs. Flatpak already disables application tests. Noninteractive tests have
a 60-second timeout; local UI tests have a 120-second timeout.

Normal tests need no database, production credentials or signing secrets.
The isolated Windows installer check explicitly selects `/CURRENTUSER`, so the
scope-selection dialog cannot stall a silent job. Administrators can run
`tests/test-windows-installer.ps1` with `-InstallScope AllUsers` from an elevated
shell to exercise machine-wide installation under a private test identity.
The disposable local PostgreSQL integration runner is not a hosted CI service.
Reports are Actions artifacts, separate from distributable packages. Other
platforms must be validated by their hosted runners; local Windows success is
not proof of a successful macOS/Linux package.

If configuration fails with `invalid reference: v0.1.0` in a dependency's clone
step, check that library's remote tags with `git ls-remote --tags <repository>`.
Publish the tested library version before rerunning the application workflow.
The Flatpak manifest must also stage each widget library under `vendor/` and set
its explicit source directory: its CMake phase runs without network access.

## Test macOS from main without a release

Open Actions > macOS package > Run workflow, choose main, leave version empty and
select ad-hoc. This runs the latest branch code, builds/tests the app and packages
a DMG without creating or changing any release/tag. After success, download the
penthario-macos-arm64 artifact. The early native file-clock check uses the runner's
actual compiler before the full dependency build.

The coordinated release workflow still builds the Windows ZIP and setup.exe.
After a successful Windows job, both are in penthario-windows-x64 artifacts even
if another platform job fails. Release attachment itself waits for all platforms.

## Publishing

Publish a GitHub Release with a numeric tag such as `0.4.9` (or `v0.4.9`).
The `release: published` event starts the coordinated Windows/Linux/macOS build;
it also covers publishing a prerelease. Ordinary pushes, pull requests, tag
pushes, draft creation and release edits do not automatically start these jobs.
GitHub does not provide an Actions trigger for saving a draft release.

Manual Release build runs remain available for explicit retries or build-only
checks. A manual branch run with a numeric version can create a v-prefixed release;
a selected-tag run must request the same version. Blank version builds artifacts
only. Prerelease suffixes and leading zeroes are rejected.

The tagged commit must contain the current workflows. Tag `0.4.8` already existed
before this correction: rerunning it continues to use the earlier workflow and
Homebrew formula. Future releases must tag a commit containing these fixes. This
change does not move existing tags or edit published release state.

`PGADM_RELEASE_VERSION` sets the executable/About and package versions. All
platform jobs must succeed before the package-attachment job runs with contents:write.
It checks the expected eight nonempty files from that workflow and the tag's
commit, creates a missing GitHub Release, or uploads only missing assets to an
existing release. Existing notes and assets are preserved.

Expected files for version 0.3.5:

- `penthario-0.3.5-windows-x64.zip`
- `penthario-0.3.5-windows-x64-setup.exe`
- `penthario_0.3.5-debian12_amd64.deb`
- `penthario_0.3.5-debian13_amd64.deb`
- `penthario_0.3.5-debian12_arm64.deb`
- `penthario_0.3.5-debian13_arm64.deb`
- `penthario-0.3.5-linux-x86_64.flatpak`
- `penthario-0.3.5-macos-arm64.dmg`

Local helpers test version resolution, asset completeness and packaging audits.
They do not publish releases. Application release versions are changed separately
from dependency fixes.
