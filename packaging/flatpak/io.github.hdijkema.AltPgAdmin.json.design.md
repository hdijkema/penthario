# Offline Flatpak source selection

The manifest stages app/dependency sources and uses local vendor overrides while
compiling inside the sandbox. CSS and dock are pinned to the same published 40-digit
commits as direct CMake builds (CSS 0.1.4 and dock 0.2.2), so offline packaging
retains the native tab/browser fixes. Cell/toolbar retain their selected tags.

The release-asset manifest test asserts version/path rewriting, all vendor overrides
and agreement with the actual CMake source pins. These portable checks do not build
or run a Flatpak; native Linux packaging remains a release gate.


CSS 0.1.5 and dock 0.2.3 immutable source pins match direct CMake builds. The CSS
source includes canonical themes and its CMake embedding template, so the offline
build needs no separately downloaded theme resources.

The CSS pin now selects 0.2.0 for native menu-line spacing. Rebuild consumers of
its enlarged style value; the source-only Flatpak graph does so automatically.

The current CSS pin is 0.3.0 for late native-menu defaults, real popup insets and
neutral tab/readable list-selection roles. It matches the direct CMake source pin.

All four widget sources are pinned to full commits containing the owner-approved
LGPL-2.0-only WITH FLTK-exception grant; cell/toolbar no longer use older tags.
The manifest contract checks agreement for all four direct/offline sources.

Current source/installed requirements are CSS 0.3.1 (padding inside hover rows)
and dock 0.3.0 (unclipped page edges). Direct and offline full-commit pins match;
all dependent static targets rebuild with the matching headers.

CSS 0.3.2 additionally removes the default native raised-menubar inset. The
source pin matches direct and offline builds; dock remains at 0.3.0.
