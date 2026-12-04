# Canonical basic table layout/output scenarios

A synthetic 12x2 table on a small authored page exercises equal-width columns,
cell paragraph line breaking and whole-row pagination. Public geometry must retain
all cells, keep row pairs together and include measured text in their cell height.
Hit tests inside either column/padding must resolve to that cell story. Cell text
selection works while cross-cell ranges reject; undo restores exact cell geometry.

PageRenderer writes a PDF and explicit per-page RGB PPMs plus a physical cell
manifest for an independent Poppler/Python check. Paths/font are command inputs;
no OS fonts or GUI participate. An oversized row rejects explicitly rather than
silently dropping text. This qualifies the initial equal-column, unsplit-row profile,
not nested/merged tables, authored column widths, repeated headers or Word parity.

## Column recomputation

The synthetic 12x2 table temporarily inserts a middle column. Canonical output must
contain 36 cells at 2080-twip equal widths, retaining original right-cell content.
Undo restores exact original grid geometry on every page. The exported PDF fixture
remains the original reviewed 12x2 result, so independent output assertions retain
their meaning instead of changing expected text/pagination to fit a new result.

## Nested canonical/PDF fixture

An outer 1x2 row contains a 1x2 inner table between Outer before/after paragraphs,
beside Outer right. Four canonical cell rectangles must fit, with the two inner
boxes inside the padded parent and deepest-story hits. Produces nested.pdf,
nested-direct.ppm and nested.json. The independent verifier creates nested-1.png
and checks text plus four raster envelopes. A raw 17-level topology with a large
page must reject specifically for the 16-level layout guard, not page overflow.

## Preferred table widths (2026-12-04)

An additional 1560/4680-twip table contains a fitted 600/1800 nested grid. Exact
outer/nested cell bounds, hit stories, structural minimum clamping and Undo are
asserted. widths.pdf, widths-direct.ppm and widths-geometry.json feed the independent
border proof, while existing automatic/nested pagination fixtures stay unchanged.

## Structural tables (2026-12-04)

The table fixture adds narrow preferred tables at left+indent, center and right, asserting exact common LayoutCell origins and one-command Undo between cases. Existing nested width/hit/raster/PDF checks remain; no Word table equivalence claim is added.

## B.1 spanning cells (2026-12-04)

Measure a top-left 2x2 owner span with unequal columns, retained paragraph flow/hits and six rectangles. Emit PDF/raster/manifest, check split returns nine owners and Undo restores exact geometry. A separate refinement case verifies unrelated horizontal extent remains unchanged.

## B.2 (2026-12-04)

Add a matching horizontal-span Word reference fixture, canonical split and join layouts, original widths, lower-table identity, hit stories, exact Undo geometry and PDF output. Existing vertical-span geometry tests remain separate.

The topology.json manifest records actual split rows, unique owner count, original unit widths and first-row physical widths, allowing the offline Word test to compare geometry despite Word grid normalization.

## Vertical cell alignment (2026-12-04)

Synthetic unequal-height cells assert top/center/bottom order and exact midpoint while retaining identical cell borders. Hit testing/selection follow shifted text. Nested flows move together; vertical spans use their combined row height. Write a dedicated PDF/geometry fixture for independent extraction.
