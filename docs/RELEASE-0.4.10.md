# Penthario 0.4.10

- Build macOS packages without requiring an Apple Developer ID account. Both
  development and release workflows now default explicitly to ad-hoc signing,
  without Apple notarization.
- Skip Apple credential import in ad-hoc mode and clear inherited signing/notary
  settings. Unknown signing modes fail; optional Developer ID mode keeps strict
  credential checks when explicitly selected.
- Include an ad-hoc opening notice in the DMG and record the selected mode in the
  workflow summary and packaging reports. macOS may warn or block first launch;
  the notice links to Apple's per-app opening guidance.
- Add executed shell/workflow regression coverage for default/explicit/invalid
  signing modes. The Homebrew and release-publication fixes from 0.4.9 remain.

The application features and Dutch/German translations from 0.4.8 are retained.
Local packaging tests and workflow validation do not establish a successful hosted
macOS compile, DMG mount or Gatekeeper installation; those still require the Apple
runner/device. This update creates no release/tag and moves no existing tag.
