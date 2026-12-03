# Saved-query and local search workflows

refreshLibrary rebuilds mapped query/history leaves and category groups from host
state. libraryMenu uses a native translated popup for copy-to-current, open-new,
rename/category and delete. The clicked leaf is selected by ContextTree. Menu cancel
is inert; deletion retains its explicit confirmation and keeps open editor buffers.
libraryAction changes only local named query files/metadata and refreshes the map.
Search/replace remains a local editor workflow; its modal now receives the current
host theme before show, independently of when the main window was themed.


## Combined save/edit form

queryDetails builds one native modal with Name, editable Fl_Input_Choice Category,
inline validation, explicit replacement consent and Save/Cancel. Literal menu
items preserve slashes in category names. New categories and an empty category
are accepted. Save-as replaces a collision only after the checkbox is checked;
rename never replaces another query. IO errors stay inline with the form open.
Cancel changes no files/bindings/dirty flags. saveNamed binds the editor only after
publication. libraryAction reuses the form and updates open bindings after success.
Ctrl+S of an existing library query remains direct with a translated saved status.

## Standard CSS fields and layout

Name and Category use CSS-aware input/compound wrappers, including shared border,
radius, focused-child and disabled states. Labels share a left alignment column
above the fields; hints begin twelve logical pixels below the category. Semantic
input labels remain available while separate native labels paint the captions.
Helper/validation labels use shared description/warning roles. Save is a CSS
primary return button; categories include the corrected Dutch caption. Theme matrix
captures include opened category popups for light/dark/classic/office.

Category choices are populated after UI caption localization. User categories
whose text matches a translation source key retain their original identity.

The saved-query tree context menu applies shared native popup defaults before
adding actions. No padding is inserted into labels, category names or menu paths.

The legacy INI import command/implementation is removed. This module now owns
only current saved-query/library workflows and does not migrate old settings.

Late native menus receive shared CSS defaults after item population so internal
row padding participates in native hover, measurement and hit testing.

Search match/replacement status and query-file confirmations resolve current
translations when callbacks run. Known storage error IDs are translated only at
the GUI boundary; category/query names and SQL remain user data.
