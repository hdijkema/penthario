# Penthario 0.4.11

- Fix macOS compilation of SQL recovery timestamps: serialize the native
  filesystem clock's full integer representation without narrowing or ambiguous
  std::to_string calls. Existing recovery data and its format remain compatible.
- Check native clock serialization early in the macOS workflow, including wide
  integer cases, before building the full application and dependencies.
- Extend regression coverage for recovery with an existing settings file and
  stale timestamps.

macOS packages remain ad-hoc signed without Apple notarization or a Developer ID
account. The DMG includes first-launch guidance. Windows setup.exe and portable
ZIP packaging remain part of the release build.

The [manual macOS workflow from main](https://github.com/hdijkema/penthario/actions/runs/47132894189) completed successfully
on 3 December 2026 after the clock fix. Local Windows application/recovery tests
and packaging checks also pass. This does not claim an Apple-notarized build or a fresh
Gatekeeper/device installation test.

All earlier application features, translations and shared FLTK library corrections
are retained. See [0.4.8 features](RELEASE-0.4.8.md),
[0.4.9 packaging](RELEASE-0.4.9.md) and [0.4.10 signing](RELEASE-0.4.10.md).
