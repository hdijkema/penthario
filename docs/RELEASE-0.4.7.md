# Penthario 0.4.7

Suggested notes for the GitHub release draft following 0.4.6.

- Explicit statement, selection, script, Explain and Explain Analyze commands;
  contextual Play on the execution-plan page with an editable ANALYZE warning.
- Visible Begin/Commit/Rollback controls and failed-transaction recovery.
- Loaded-result search, sorting/filtering and explicit retained versus full exports.
- Structured SQL error navigation and periodic unsaved-workspace recovery.
- Combined named-query save/edit form with categories and replacement validation.
- Copy selected SQL or the complete query as a JavaScript array, preserving Unicode,
  escaping and blank lines.
- Shared light, dark, classic and Office themes, consistent editable input frames,
  improved single-click tabs and table wheel scrolling.
- Roomier native menus through shared fltk-css 0.2.0, with configurable extra row
  spacing. Native horizontal margins and keyboard/mouse handling are retained.
- About > Libraries shows build/client versions, license labels and project/license
  links, in the active theme and supported interface languages.

Windows/MSVC local build/tests qualify this increment. Existing platform/installer
and product-readiness limits remain in VALIDATION.md and PRODUCT-READINESS.md;
a release draft does not imply fresh macOS/Linux runtime or clean-machine testing.

Follow-up UI corrections before drafting: measured popup gutters on both sides,
neutral active About tabs and readable native tree/list selection colors.
Shared CSS version is 0.3.0; existing menus retain native shortcuts/checks/submenus.
No true CSS-disable option is included in this release.

Additional cleanup: the obsolete legacy INI workspace import is removed. Shared
widget notices/About labels use LGPL-2.0-only WITH FLTK-exception; independent
dependencies keep their terms. The dock float glyph shows overlapping windows.
