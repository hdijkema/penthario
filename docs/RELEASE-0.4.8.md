# Penthario 0.4.8

Release notes for 0.4.8, including the unreleased 0.4.7 work since published 0.4.6.

- Expanded Dutch and German interface translations: 425 catalog messages, including
  confirmation dialogs, dynamic statuses, progress, search and About text.
- Source checks now reject missing literal message IDs/menu captions, untranslated
  native alerts and inconsistent printf placeholders.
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
- Roomier native menus through shared fltk-css 0.3.2, with configurable row
  spacing and horizontal padding inside the hover highlight. Native keyboard/
  mouse handling, checks, shortcuts and menu text are retained.
- About > Libraries shows build/client versions, license labels and project/license
  links, in the active theme and supported interface languages.

Windows/MSVC local build/tests qualify this increment. Existing platform/installer
and product-readiness limits remain in VALIDATION.md and PRODUCT-READINESS.md;
a release draft does not imply fresh macOS/Linux runtime or clean-machine testing.

Follow-up UI corrections before drafting: padding within hovered menu rows,
neutral active About tabs and readable native tree/list selection colors.
Shared CSS version is 0.3.2; existing menus retain native shortcuts/checks/submenus.
No true CSS-disable option is included in this release.

Additional cleanup: the obsolete legacy INI workspace import is removed. Shared
widget notices/About labels use LGPL-2.0-only WITH FLTK-exception; independent
dependencies keep their terms. The dock float glyph shows overlapping windows.

Dock tabs use fltk-dock 0.3.0 and no longer add a redundant white selection strip
over the top edge of their page. Tab/page geometry and float actions are retained.

The native menubar uses flat default geometry so its active title meets the
pulldown with only the native one-pixel seam, without raised-box spacing.

PostgreSQL/OS diagnostics and tool logs retain their original technical text.
SQL keywords, identifiers, query contents, category names, result data, versions
and license/project names are preserved. Completion status/timing is localized
from structured worker fields on the GUI thread; workers do not read UI locale.
