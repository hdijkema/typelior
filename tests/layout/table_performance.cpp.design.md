# Bounded large-table campaign

Uses a pinned explicit font and an isolated artifact directory. Creates 64x16
cells, runs three full canonical layouts and records median elapsed time, performs
24 row/fill/border edits with two independent TextEditor selections, verifies exact
Undo/Redo ownership, and measures a bounded 800x600 RGB tile. CSV records actual
local measurements. CTest supplies a 60-second hang guard; timings are observations,
not a general latency or maximum-document-size guarantee. No user data or GUI.
