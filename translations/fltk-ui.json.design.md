# Native UI translation catalog

Readable English message IDs map to Dutch and German values; i18n embeds it through
a generated header. Context actions and standard FLTK Cut/Copy/Paste captions now
have current translations. Both language entries are required by the catalog test,
including placeholder/newline consistency and duplicate-key rejection.
CMake watches this JSON so changes become visible in incremental builds.
