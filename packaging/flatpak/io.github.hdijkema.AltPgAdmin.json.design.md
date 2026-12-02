# Offline Flatpak source selection

The manifest stages app/dependency sources and uses local vendor overrides while
compiling inside the sandbox. CSS and dock are pinned to the same published 40-digit
commits as direct CMake builds (CSS 0.1.4 and dock 0.2.2), so offline packaging
retains the native tab/browser fixes. Cell/toolbar retain their selected tags.

The release-asset manifest test asserts version/path rewriting, all vendor overrides
and agreement with the actual CMake source pins. These portable checks do not build
or run a Flatpak; native Linux packaging remains a release gate.
