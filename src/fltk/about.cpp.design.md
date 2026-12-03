# About and dependency/license tabs

Window::about is implemented here, separately from query/window orchestration.
It composes native Fl_Tabs with application identity and a scrollable library
inventory. The current theme applies to both pages and Help views; labels/headings
use the existing translation catalog. Dialog placement uses its own key.

libraryHtml escapes display values and generates one row per dependency with
version, license label, homepage and license hyperlinks. Static metadata comes
from libraries.h; JSON/FLTK use header macros and PQlibVersion reports the loaded
client without connecting. pqVersion handles both modern and pre-10 numbering.
Native Help handles links. Constructing/showing this dialog needs no network;
only explicitly following a link opens the browser. Packaged notices remain
available independently of links; transitive client/tool/codecs are documented.

Stack widgets detach in reverse construction order before their parent groups
are destroyed. The scoped SVG copy outlives the modal and is detached before
cleanup. No clipboard/session/query/settings content changes; only normal dialog
geometry is retained. The native test checks both tabs, actual versions/links and
light/dark rendering using synthetic settings, and never opens external links.

The application subtitle/slogan are translated separately before composing the
version label, so the version/project identity never becomes a catalog key.
