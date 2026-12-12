# Contextual spacing geometry qualification

Standalone installed engine/renderer/DOCX consumer using a pinned font and explicit
output directory. Synthetic body pairs test one-sided residual spacing, both sides,
explicit false, same-ID direct formatting and distinct IDs with a shared base.
Assertions read actual LineBox tops/heights rather than the private spacing helper.
Strict DOCX reopen must retain geometry and authored amounts/source snapshots.
A normal embedded-font PDF is emitted for independent visual inspection.

Horizontal/rotated cells verify actual line gaps and automatic row-height changes;
rotated AutoFit must retain a usable width. A bounded keep chain fits a single
page only when reservation uses effective spacing. These are synthetic Windows
geometry contracts, not live Word, every compatibility mode or performance proof.

## Contextual spacing qualification (2026-12-09)

The reduced font fixture uses a direct tracking change rather than requesting an unsupplied bold face. Both one-sided residual directions are tested. Additional synthetic split rows assert paragraph order, per-page gaps and reduced page count; nested tables and separate cells must keep identical line/cell geometry when no direct paragraph adjacency exists.

The rotated gap assertion uses the last line of the preceding paragraph: compact rotated words may wrap into several columns. Measuring from its first line incorrectly included its own remaining lines as spacing; the original failed probe is retained in the qualification journal.


## Actual Word-reference correction

Disabled-context and unequal-style boundaries now require the ordinary maximum (240 rather than additive 440 twips). Contextual suppression examples retain their existing one-/both-sided rules. Cell row deltas and split fragments use the same maximum, while nested table/story boundaries remain independent.
