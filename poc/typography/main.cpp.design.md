# Font, shaping and raster independence probe

Font owns a HarfBuzz mapped blob, face and native OpenType font plus an independent
FreeType library/face borrowing the blob bytes. FT resources are released before
the blob, including constructor failure paths. Both faces refer to face index zero
of the same bytes and must agree on units-per-em. Calls are single-threaded; no
application document, mutable face or rasterizer is shared across workers.

shape validates UTF-8 through writer/utf8proc, then supplies one explicit direction,
script and language to HarfBuzz. Monotone-grapheme clusters preserve UTF-8 byte
attachment. Only the OpenType shaper is requested, with an optional feature toggle.
Returned Glyph values retain ID, byte cluster, x advance and x/y offsets. The tiny
helper is research code for fixed short strings, not a production bidi/itemization,
font-fallback or hostile-input interface. No scalar/glyph/caret indices are mixed.

metrics_and_raster compares unscaled A advance from HB and FT, tests the pinned
font's AV kerning, rasterizes a glyph at 16/32 pixels and checks that neither raster
size changes the HB design-unit advance. Twips are computed from font units and
authored point size, independently of viewport pixels. Raster bitmap existence is
checked, not screenshot accuracy, hinting policy or screen/PDF visual equivalence.

unicode_runs checks combining attachment, explicitly directed Hebrew glyph/cluster
order and a missing glyph exposed as ID zero. It does not reorder mixed paragraphs,
implement fallback, test Arabic/Indic shaping or claim emoji/variable font support.
FT/HB already implement the generic font and shaping algorithms; none is copied.

CTest runs on the explicit hash-pinned Liberation Serif file. The source font is
not redistributed. Invalid arguments/errors return nonzero even in Release builds.
No filesystem output, GUI, network, Word, PDF writer or performance claim is involved.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
