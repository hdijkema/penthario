# Theme composition and native policy

Theme::load composes the standard light/dark/classic/office source from fltk-css,
then the Penthario-only SQL/result/icon overlay, then optional runtime user CSS.
parse commits before any palette or preference mutation. The library's canonical
CSS is embedded in fltk-css; application overlays are generated into themes.h.
Light/dark/office opt into the existing flat native scheme; classic uses base.
Native palette and CSS-aware field frames stay distinct responsibilities. This
module owns no widgets and the stylesheet outlives every consumer.
