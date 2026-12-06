# row_fragments.cpp design

## Simple row continuation increment (2026-12-05)

Synthetic oversized row with unequal fonts, short/blank cells, repeated headers and UTF-8. Checks line conservation, exact source hits, multi-page selection, logical heights, horizontal merges, exact clipping, guarded nested/vertical/chain/alignment cases, cancellation and keep-lines. Writes PDF and direct raster artifacts; no user documents.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

The fixture asserts actual UTF-8 bytes for the accented character before layout;
the independent PDF check requires that exact character, not a replacement or
question mark. A 1,031-line case checks whole-line conservation and termination
over more than 80 pages, reporting elapsed time without a machine-specific SLA.

A separate ordinary soft-wrap source has no hard line breaks. It checks contiguous
first/last UTF-8 byte coverage across pages and progress when keep-lines is too
large for a fresh body. This complements the explicitly numbered hard-break/PDF
conservation fixture.

## Cell paragraph links

Keep-next is now supported for direct cell flow. The prior unsupported terminal-flag case becomes a positive inert-terminal regression; nested/span/alignment guards remain unchanged.

## Nested continuation increment (2026-12-06)

A small nested table in a short sibling is now a supported regression; unsupported outer vertical spans and alignment remain guarded. Broader nested bands have their own nested_flow fixture.

## Fragment alignment increment (2026-12-06)

Center/bottom no longer belong to unsupported horizontal outer profiles. The remaining oversized unpermitted vertical-band case stays guarded; dedicated cell_alignment fixtures own alignment assertions.
