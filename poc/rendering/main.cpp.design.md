# Rendering proof: one positioned display list, two output backends

Font maps explicit hash-qualified bytes through HarfBuzz. A FontBacking owns FT
face/library and a retained HB blob reference, attached to cairo_font_face user
data. Its destructor runs with Cairo's actual last reference, including caches;
the wrapper cannot free FT memory while Cairo still uses it. C++ unique_ptrs clean
up failure paths and contexts/surfaces. The synthetic bitmap surface owns its own
pixels so delayed PDF emission cannot read a dead stack buffer.

shape validates UTF-8, forms one explicitly directed/scripted/language run and
stores glyph IDs, point positions and logical-byte clusters. RTL glyphs stay in
visual order; logical cluster groups are reversed into text order and Cairo's
BACKWARD association flag handles the mapping. Missing glyphs fail explicitly.
This is not paragraph bidi, fallback or line breaking. There is no toy text API
that might reshape differently on each backend.

draw consumes the exact same Line list for Cairo image and PDF surfaces. Font
hint metrics/style are disabled; HB design units convert to authored point size.
The page dimensions derive from DocumentState's twips/20, matching the rounded
DOCX reference page inputs. The PDF has two explicitly positioned pages, vectors
and an embedded synthetic image. PAGE/NUMPAGES footer text uses real engine field
definitions with explicit synthetic occurrences; it is not automatic pagination.

The direct image uses 150 dpi and library-owned ARGB pixels. write_ppm emits a
simple research raster without enabling Cairo PNG codecs. Independent tools
convert/render/inspect artifacts. CTest checks producer errors; verify.py checks
actual PDF fonts, text, page dimensions, image pixels and line ink envelopes.
Visually reviewed pages show legible Latin/combining/Hebrew text and footers.
Full RTL extraction, tagged output/accessibility and representative typography
remain qualification work; Poppler inserts layout spaces/bidi marks into the RTL
sample even though the characters/order and visual output are preserved.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
