# Native UI translation catalog

Readable English message IDs map to Dutch and German values; i18n embeds it through
a generated header. Context actions and standard FLTK Cut/Copy/Paste captions now
have current translations. Both language entries are required by the catalog test,
including placeholder/newline consistency and duplicate-key rejection.
CMake watches this JSON so changes become visible in incremental builds.
# SQL readiness messages

Explicit execution, transaction state, loaded-row exploration, error navigation,
export rerun confirmation and recovery messages have Dutch and German entries.
SQLSTATE, identifiers and query text remain unmodified. Dynamic status fragments
are translated separately from server text.

The combined Save/Edit query form, replacement consent, inline validation and saved
status messages have Dutch/German entries. Contextual Play has F7/Shift+F7 tooltips;
the editable ANALYZE warning explains actual execution beneath the options.

Office is a standard-theme menu entry and Category is translated as Categorie /
Kategorie in the shared-field save/edit form. Identifiers and category values are
user data and remain untranslated.

Copy as JavaScript array and its conversion-error alert have Dutch/German
translations. The same command caption is used by Edit and the SQL context menu;
generated JavaScript and SQL contents are never localized.

Library inventory headings, project/license links and version/notice explanations
have Dutch and German translations. Version numbers and proper library names
remain unchanged.

Unused legacy Import/Workspace command captions are removed with the feature.

The 0.4.8 audit expands the catalog to 425 messages, including dynamic status and
confirmation text, progress/search summaries and known storage/execution errors.
Source literal IDs/menu captions and native alerts are also checked, along with
printf as well as Qt-style placeholder consistency. SQL command names and native
language names intentionally retain their proper spelling. PostgreSQL/OS/tool
diagnostics remain technical source text; this does not promise their translation.

Result-name editing captions and validation are translated into Dutch/German.
The result name itself is user data and remains unchanged. Run statement/Run
script captions now explicitly distinguish the cursor query from the whole script;
the ordinary Play tooltip names both F5 and Ctrl+F5 without changing behavior.
