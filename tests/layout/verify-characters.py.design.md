# Independent mixed-font PDF/raster verification

pypdf reads the real engine PDF and checks the words bold/small/large/cafe-accent
against embedded Serif bold, Mono italic, Sans bold and Serif bold-italic faces
and effective sizes 11/9/22/14 pt. Cairo may encode Tf=1 and put size in Tm; the
visitor transforms the vertical font-size vector through text/current matrices,
rather than treating Tf alone as effective point size. It normalizes extracted
Unicode only for comparison, never authored bytes. Fonts require ToUnicode and
embedded data; retained cell text is checked independently.

Poppler rasterizes at 96 dpi. Pillow compares the 600x400 production raster with
that independent result: mean RGB error below 2.5/255 and ink-envelope corners
within two pixels. verification.json records measured error. This is bounded
antialias-tolerant evidence, not pixel-perfect equality, Word compatibility or a
representative performance benchmark. Python/Pillow/pypdf/Poppler are optional
test tooling and add no runtime application dependency.

## Managed styles, SDK 0.3

The independent reader also inspects named-style.pdf, requiring actual body/cell text and transformed 22-point PDF glyphs after a definition update.

## Compact Font group and appearance

Independently inspect actual PDF Tm/Tf shown-text operators: high-level text visitors
may coalesce several Tm changes within one face. Require 14/9.1 pt, opposite script
baselines, searchable text and independent yellow/red pixels. Poppler at 96 dpi
renders the same 600x400 viewport; mean RGB error must stay below 1/255.

## Font tab and effect delivery (2026-12-01)

Poppler rasterization is compared with the production raster, using a mean RGB tolerance
below 2/255 plus ink-box agreement within one pixel for dense pattern/outline
antialiasing. Blue underline pixels are required. pypdf checks one searchable text
instance per paint effect; pdftotext additionally verifies original Unicode through
Cairo PDF ActualText, which pypdf does not interpret. Hidden text must be absent. No
Word equivalence is inferred.
