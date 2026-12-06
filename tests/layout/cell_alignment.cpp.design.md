# Continued-cell vertical-alignment proof

Four synthetic single-row/span cases mirror the Word oracle's authored concepts.
All text geometry uses an explicit font and 264-twip exact line pitch. Source ink
occurs once on page zero for short aligned content. Checks physical inner-box
center/bottom gaps, hits, source snapshots and Undo. Authored before/after spacing
remains separate from alignment slack. Nested long child flow checks containment,
source hits and header conservation through shifted geometry. Rotated outer flow
remains guarded. PDF/PPM artifacts go only to the explicit owned directory.
This verifies engine geometry, not exact Word fonts/row-height/pagination parity.

Final Undo checks the marker line top and baseline exactly, in addition to the
restored cell frames and physical alignment gaps.
