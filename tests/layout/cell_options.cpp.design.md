# Test design

Owned in-memory table/font fixture checks wrap/no-wrap/explicit-LF fitted line counts, exact inline extent, source hit/carets, inherited/explicit/nested defaults, opt-out materialization and Undo frames. Outputs one PDF at an explicit owned artifact path. No GUI/user data/Word session.

## Word policy / architecture report increment (2026-12-07)

Short explicit fitted lines require inline_scale == 1: expansion changes cluster spacing, not glyph outlines. Width/source-hit and Undo tests remain unchanged.
