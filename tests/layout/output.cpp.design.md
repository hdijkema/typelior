# Canonical layout to bitmap and PDF

The producer creates 80 synthetic body paragraphs plus title and explicit final
page break, then calls the public installed layout API once. The pinned first
profile yields four pages with 55/55/51/1 lines. paint consumes those exact glyph
IDs, twip placements, advances, offsets and text clusters for both Cairo backends;
it does not shape, substitute fonts, wrap or paginate independently.

Cairo font backing owns a FontFace copy, FT library and FT face through Cairo user
data, so delayed PDF/scaled-font caches cannot outlive their borrowed font bytes.
A small per-producer face list avoids redundant faces and has no shared mutable
global cache. Logical cluster groups and the RTL association flag preserve the
text-to-glyph mapping. This output fixture is Latin/combining text; mixed-script
geometry is separately exercised by paragraph tests, not claimed as PDF-qualified.

The PDF uses document twips/20. The direct first-page raster uses 150 dpi, emitted
as PPM to avoid introducing image codecs into the engine. geometry.json records
actual page dimensions and first-page line regions for independent verification.
Producer checks pin line/page counts; extraction also independently checks them.
The script is research/test output plumbing, not a finished library PDF exporter.

## Step 3.2 promotion

The fixture now requests the installed renderer and uses PageRenderer for both
PDF and owned RGB output. The old private Cairo/FT bridge has been removed from
this test producer and is maintained once in writer/src/render.cpp. Geometry.json,
PPM interchange, pinned four-page counts and the independent verifier are retained.
This now qualifies the same production renderer used by the native widget.

Before writing the unchanged output artifacts, the test raises one glyph outside
its nominal line and measures PageRenderer::ink_bounds. Every nonwhite pixel in a
96 dpi raster must lie within the measured outlines plus two device pixels.
An empty line must report no ink. This specifically guards incremental damage
against missing accents/overhangs; it does not alter the canonical PDF fixture.
The explicit temporary raster palette must produce blue paper/white ink and reject
out-of-range RGB components. Normal raster/PDF artifacts keep their original colors.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Style-pane and raster qualification (2026-12-02)

The renderer contract also verifies grayscale default, rejection of an invalid LCD enum without state change, neutral grayscale channels and changed RGB/BGR opaque text sampling. Existing ink-bound, glyph-position, PDF text/font and page fixtures remain authoritative.


## Retained outline bounds

Sixteen source/paint mutations are rendered through 24-pixel strips using a warm
renderer and an independent fresh renderer. Every RGB byte must agree. Controls
include raised/moved glyphs, highlight, wave underline, shadow/outline, vertical
and horizontal clips, an inline image placeholder, a rule, a paragraph band, horizontal font scaling,
a new synthetic oblique face, quarter-turn rotation and exact-line clipping.
This catches stale bounds that a whole-page raster comparison can miss.
