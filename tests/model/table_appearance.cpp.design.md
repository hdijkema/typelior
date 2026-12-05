# Shared table appearance model test

Synthetic headless document only. Validates unique shared edges, repeated no-op,
style/shading ownership, merge/refinement, band remapping, split/join and atomic
invalid-input rejection. No FLTK, user data or OS clipboard. Tests the public edit
contract independently of modal control wiring and Cairo paint qualification.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.
