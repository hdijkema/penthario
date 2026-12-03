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

aboutLogo rasterizes the embedded SVG on the GUI thread before attaching it to
the image box. It composites the straight RGBA pixels against the themed page
surface in CPU memory, returning an owning, three-channel Fl_RGB_Image. This
avoids the Windows display-driver AlphaBlend path for this logo, including its
scaled-image path that does not recover when an alpha transfer fails. No external
image file, codec service, GPU or additional dependency is needed. The highest
connected screen scale sets raster resolution; logical size remains 112 square.
Reopening About regenerates the image for the current theme and screen setup.
If rasterization fails, the box shows the application name instead of staying blank.

Stack widgets detach in reverse construction order before their parent groups
are destroyed. The scoped RGB image owns its pixel array, outlives the modal and
is detached before cleanup. No clipboard/session/query/settings content changes; only normal dialog
geometry is retained. The native test checks both tabs, actual versions/links and
classic/office/light/dark rendering using synthetic settings, and never opens external links.
Application-page captures assert actual blue/turquoise artwork pixels and themed
corners as well as an alpha-free image, so a valid-but-invisible image cannot
pass solely through the existence of a widget pointer. Windows Server 2019/RDP
display behavior still requires confirmation on that environment; the exact
cause of the reported missing logo has not been reproduced locally.

The application subtitle/slogan are translated separately before composing the
version label, so the version/project identity never becomes a catalog key.
