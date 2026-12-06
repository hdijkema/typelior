# Nested row-band pagination proof

Synthetic immutable document: one opted-in outer data row contains 18 exact child
rows and two child headers. The outer table also has a header. Layout checks every
child band/cell stays intact and inside the body, data ink once, both header levels,
source logical heights, deepest child hits, blank parent/sibling hits and selection
across repeated headers. Text before/after the child retains canonical UTF-8.

An atomic child vertical span with centered/rotated paragraphs checks translated
inverse-hit frames. Points are just inside the first caret, avoiding the shared
paragraph boundary. Other cases disable child repeats, keep a fitting child whole,
reject oversized child bands/header prefixes and unsupported outer spans, and Undo
back to exact baseline geometry. It writes PDF and direct Cairo PPMs in the explicit
artifact directory; independent extraction/raster validation is a separate test.
No user documents/fonts/recovery/clipboard state or live Word are used.

A second child table in the sibling cell consumes independent prefixes and ends
before its peer. Its repeat headers stop when its canonical contents are exhausted.
