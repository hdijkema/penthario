# Native application entry point

main resolves the settings path, optional language and diagnostic command-line
flags before constructing the native Window and owned stylesheet. The persisted
language defaults to Dutch; --language overrides it. --version prints the CMake
build version without showing the GUI. Unknown arguments return an error.

--settings-file provides an explicit isolated workspace. --startup-check shows
then closes an owned window, without automatic SQL execution; --startup-report
writes requested timing/version diagnostics. Ordinary startup enters Fl::run.
The scoped image outlives the window icon. Top-level startup failures retain their
stderr details and show a translated alert unless running the smoke check.
