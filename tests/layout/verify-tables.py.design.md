# Independent table PDF verification

Consumes only explicit build artifacts. pypdf checks page dimensions, exact cell
labels/Unicode and embedded fonts; Poppler rasterizes the generated PDF at 96 dpi.
Pillow compares all 24 cell text envelopes with the direct engine raster within
two device pixels, excluding grid borders, then checks physical top/left grid ink
separately. A JSON report records actual pages/cells and the qualified scope.

No engine/layout API is imported. This catches missing fonts/text, wrong cell
positions, missing borders and screen/PDF divergence; it does not establish Word
equivalence, logical tagged-PDF table semantics or advanced table behavior. Native
GUI capture and editing have separate tests. Failures propagate to CTest.

## Independent nested output

In addition to the original 24-cell/two-page proof, pypdf reads nested.pdf and
requires the six parent/inner labels. Poppler independently renders the page;
four canonical cell crops compare direct/PDF ink envelopes within two device pixels.
The report records nested_cells_checked=4. These are actual production renderer
artifacts, not a PDF drawn by the verifier. No Word or user data is used.

## Preferred table widths (2026-12-04)

The preferred-width fixture independently rasterizes widths.pdf with Poppler,
checks its text/6 cell regions and verifies visible borders at canonical unequal
outer/nested coordinates in both PDF and direct raster. This is geometry evidence,
not full Word/DOCX equivalence or tagged table PDF qualification.

## B.1 spanning cells (2026-12-04)

Independently render spanning output through Poppler, inspect PDF text once per label, require visible owner borders and paper at imaginary internal span edges. Preserve existing dense/nested/preferred-width proof.

## B.2 (2026-12-04)

Independent pypdf extraction sees every Span label once in both split-table.pdf and joined-table.pdf. Existing Poppler border/raster and legacy preferred/nested checks remain.

## Vertical cell alignment (2026-12-04)

Independently extract aligned PDF text and coordinates using pypdf. Labels occur once; PDF baseline order and midpoint agree with top/center/bottom placement. Existing font/border checks remain intact. This is not a full Word rendering parity claim.
