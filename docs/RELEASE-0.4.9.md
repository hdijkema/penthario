# Penthario 0.4.9

Release packaging update following 0.4.8.

- Fix macOS builds failing before compilation because Homebrew could not find
  `libpq@18`. Installation, SDK discovery and bundled dependency notices now use
  the available `libpq` formula consistently. The workflow reports the installed
  PostgreSQL client/tool versions.
- Build Windows, Linux and macOS packages automatically when a GitHub Release is
  published. Ordinary pushes, pull requests and tag pushes no longer start the
  full build. Explicit manual builds remain available.
- Add regression coverage for Homebrew formula/notice collection and release
  event/action/version routing.

The interface and application features introduced in
[0.4.8](RELEASE-0.4.8.md) are retained, including expanded Dutch/German
translations, explicit SQL/transaction controls, result exploration, recovery,
JavaScript-array copying and the shared theme/menu/docking improvements.

Local checks cover 15 macOS packaging tests, release-version resolution, portable
workflow/manifest contracts and shell syntax. Actual macOS bundling, signing and
notarization still require the hosted Apple runner. This update does not move
existing tags or publish a release.
