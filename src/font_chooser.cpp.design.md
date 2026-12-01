# Canonical font-name masks and UI-only history

configure_font_chooser shares font_families with Home/styles, prepends the translated
inherit choice where needed and supplies translated section captions. All instances
share one in-memory MRU while keeping independent selections; no SQLite/file IO is
added. The generic component remains unaware of Turjan or application commands.

In paginated builds, draw_name loads an owning binding through FontCatalog.load,
which does not retain preview faces or advance the document resource generation.
It creates a synthetic paragraph containing the family name at 13 pt, uses exact
canonical layout and retains only its first line for clipped row rasterization.
The same byte/index/axes/synthesis and fallback rules used by authored text apply.
No page reflow, document revision or undo entry is produced by browsing/hover.

An LRU holds at most 48 name/geometry/DPI masks, with an estimated 16 MiB RGB+RGBA
pixel budget (retaining one current row). Black-on-white coverage becomes an alpha
mask tinted with the widget's contrasted row color. Screen scale is included in
the key; theme selection recolors without reshaping. Each image borrows its owned
RGBA vector and is destroyed before replacement. Font loading/rendering errors
fall through the widget's native preview path. Engine/Cairo dependency caches are
outside this pixel-cache bound; representative overall memory/latency is unmeasured.

Actual Home popup tests assert no snapshot/resource-generation changes on cancel,
commit through the real host callback, nested style-modal restoration and light/
dark captures. Font resource tests separately prove load leaves generation intact.
No existing authored property, schema, payload or selected-character policy changes.

configure_font_sizes supplies the same fixed point list to Home, Modify style
and Font/Style font. It creates no custom widget, model state or persistence.
Fl_Input_Choice retains free text, so sizes outside the list and decimal commas
continue through the existing parse_points and 1-200 point validation paths.

## Font tab and effect delivery (2026-12-01)

configure_font_sizes consumes the shared point list; Font/Style font uses that same list
in its native always-visible browser. The existing OS catalog, MRU and canonical popup
preview policy is retained.
