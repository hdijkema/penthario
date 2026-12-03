# Explicit macOS CI signing selection

The GUI-free shell helper reads PENTHARIO_SIGNING_MODE (default ad-hoc). In ad-hoc
mode it appends empty signing identity, notary profile and keychain to the runner's
GITHUB_ENV, preventing inherited settings from requesting Apple signing. It writes
a visible notice and summary. developer-id only records the selected mode; the
workflow's guarded import step owns credential validation/import and notarization.

GITHUB_ENV and GITHUB_STEP_SUMMARY must name writable runner-owned files. Unknown
modes or missing required output paths fail. No keys/accounts are read and no
Apple subprocess is invoked. Portable tests execute all branches with synthetic
environment values and temporary output files, without desktop/user state.
