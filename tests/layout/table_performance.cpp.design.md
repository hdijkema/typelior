# Bounded large-table campaign

Uses a pinned explicit font and an isolated artifact directory. Creates 64x16
cells, runs three full canonical layouts and records median elapsed time, performs
24 row/fill/border edits with two independent TextEditor selections, verifies exact
Undo/Redo ownership, and measures a bounded 800x600 RGB tile. CSV records actual
local measurements. CTest supplies a 60-second hang guard; timings are observations,
not a general latency or maximum-document-size guarantee. No user data or GUI.

## Structural preflight regression

An isolated LayoutSession publishes the synthetic table before a detached
candidate privately merges and resplits two cells. The candidate must reuse
measurements and exactly match uncached page/row/cell/glyph/caret geometry. Changed
text/style/margins and replaced font resources compare independently with cold
layout. Invalid dimensions and an unplaceable exact-height row reject; a subsequent
valid preview remains correct. The live document, history label and ID frontier
are unchanged by all previews, including failures. The source session is destroyed
before the original large-table edit/paint measurements run.
