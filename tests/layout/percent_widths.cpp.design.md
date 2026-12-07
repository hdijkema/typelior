# percent_widths.cpp

Headless integration fixture using installed turjan::renderer and turjan::docx.
Eleven synthetic snapshots exercise percentage and physical widths, alignment,
indent, margins, fractional/full widths, nested tables, containing-page resize
and Undo. Independent expected formulas exclude engine measurement helpers.
Each case writes a native PDF and actual engine DOCX plus geometry/case manifests;
reimport verifies modern relative properties and total width within OOXML twip
rounding. The font comes from the explicit pinned layout-test argument.

No existing documents, preferences, recovery or clipboard are read. Input/state
is in memory, outputs use the named build directory. Failure throws to a nonzero
exit. Native formula assertions are exact within floating-point epsilon; retained
Word comparisons separately name border-width/origin gaps, not general parity.
