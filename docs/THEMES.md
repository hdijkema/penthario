---
title: Themes and custom CSS
description: "Choose light, dark, classic or Office themes and customise penthario with local CSS overrides."
---

# Themes and custom CSS

Dark is the default for new workspaces and workspaces without a saved theme.
An existing saved theme choice takes precedence.

Choose **View → Theme → Light, Dark, Classic or Office** to change the application's
appearance. The choice is saved with the workspace. Switching themes preserves
SQL, query results, column widths and docking positions.

**Load CSS…** adds a local UTF-8 stylesheet to the selected built-in theme.
**Reload CSS** rereads that file after editing it. **Save stylesheet…** exports
the current combined stylesheet, which is a useful starting point. Selecting a
built-in theme clears custom overrides. The saved workspace remembers both the
base theme and the custom file path; keep the file available when moving settings.

For example, load this file over the Dark theme:

```css
editor { background: #15202b; color: #e7edf3; font-size: 15px; }
syntax.keyword { color: #8acaff; font-weight: bold; }
cell.header { background: #294259; }
icon.run { color: #8fe0ad; }
```

Generic sources live in the sibling `fltk-css/themes/` repository: light, dark,
classic and office. CMake embeds their text in the CSS library, exposed by
`FLTK_Css::theme_source`. Penthario's `assets/themes/` now contains only SQL,
result-cell and icon overlays, embedded into its generated `themes.h`. No loose
CSS files are required for defaults. The library also installs editable CSS under
`share/fltk-css/themes`; external overrides still load at runtime without rebuilding. Custom files are
limited to 256 KiB. Invalid CSS leaves the active theme unchanged; if a saved
file cannot be loaded at startup, the application uses Dark and reports why.

## Styling scope

The application uses fltk-css's supported CSS subset, together with native FLTK
widget properties and palette colors. This controls colors, fonts and supported
borders; it does not provide browser layout, web fonts or arbitrary HTML styling.
Dock panels use ordinary FLTK properties and require no additional CSS dependency.

Selectors used by the application include:

| Selectors | Purpose |
| --- | --- |
| `window`, `group`, `label`, `menu`, `tabs` | Main surfaces and text |
| `panel`, `header`, `splitter`, `scrollbar` | Docking and query pane surfaces |
| `button`, `input`, `tree`, `editor`, `display`, `table` | Widget appearance |
| `cell`, `cell.header`, `cell.section`, `cell.status`, `cell.null` | Result cells |
| `syntax.keyword`, `syntax.comment`, `syntax.string` | SQL highlighting |
| `icon.connect`, `icon.profile`, `icon.new`, `icon.run`, `icon.cancel` | Toolbar strokes |

The built-in files demonstrate `color`, `background`, `selection-color`,
`border-color`, `border`, `border-radius`, `font-family`, `font-size` and
`font-weight`. CSS button states include `:hover`, `:active` and `:disabled`.
State styling applies to CSS widgets; ordinary native controls use their FLTK
appearance and the shared palette. Native menus, tooltips and newly opened dialogs
follow that palette. Operating-system title bars and file pickers retain the
system appearance.

## Development

`Theme::load` parses the base stylesheet plus optional overrides before changing
the FLTK palette. `Theme::apply` delegates native widget properties to fltk-css;
`Window::applyTheme` updates dock panels, toolbar SVGs and each query tab's syntax
colors. Result cells resolve their own fltk-cell styles from the same stylesheet.
Toolbar layout and SVG image ownership are supplied by fltk-toolbar. Icon color
selection remains application-specific.

Edit `translations/fltk-ui.json` directly for interface translations. Source keys
are English, with Dutch and German values. `tests/check-translations.py` checks
duplicate messages, completeness and placeholders as part of CTest.


Standard fields retain CSS borders and focus states; the editable category uses
Fl_Css_Input_Choice so both its field and popup have boundaries. Dark is based on
the official [VS Code Dark Modern palette](https://github.com/microsoft/vscode/blob/main/extensions/theme-defaults/themes/dark_modern.json),
with stronger field boundaries for this renderer. Office adapts neutral/light and
brand colors from [Fluent](https://fluent2.microsoft.design/color-tokens).
These adaptations share widget roles across applications, not whole Word/VS Code
interfaces. Document canvas and application accents belong in local overlays.

The shared standard themes now set `menu-line-spacing: 10px`, activated through
apply_palette. User CSS can override the global menu rule with 0..32px; four is
the native default. This is process-wide extra row spacing, not horizontal padding.
Native left/right title/check/shortcut/submenu geometry is preserved.

Current shared CSS 0.3.0 provides eight extra logical pixels on each popup edge
through real menu-box geometry. Native outer top/bottom insets grow too; row spacing
remains independently controlled. Main dropdowns and SQL/result/library context
menus use it. Standard tabs use neutral active surfaces; light/dark list-selection
colors are tuned for readable native text. No labels are padded or renamed.

Classic is not CSS off. CSS currently affects native widget properties, shared
palette/menu metrics and optional flat boxtype painters, plus adapter drawing.
A true off switch is not implemented; selecting a theme or clearing rules does
not restore all already-mutated state. Native startup mode with restart is the
proposed simpler route; live restoration needs an explicit lifecycle design.
