# Character command qualification

Synthetic public-core tests verify selected words and nested letters, unaffected
neighbors/other view/snapshot, mixed property state, atomic undo, caret pending
attributes without an authored revision and styled insertion. Selection movement
clears obsolete attributes. Split/join preserve exact spans; right paragraph
default fonts survive joins and styled suffixes survive deletion. Removing all
styled text leaves no stale spans. Invalid family/UTF-8/grapheme endpoints and
malformed imported spans reject; valid checkpoint import retains formatting.
Cell formatting remains local to its selected text/story. No display, fonts,
clipboard, file or normal recovery is accessed. This is the application-owned
engine qualification target, not a second formatting implementation.

## Compact Font group and appearance

Appearance fixtures check independent/mixed state, invalid-color rollback,
clear/undo and exact styles through variable-width Unicode case conversion. Long s
plus e acute becomes S plus E acute without losing the styled first span.

The case fixture also anchors a bookmark and field inside the converted word,
tracks old and newly registered ranges with before affinity and checks forward/
undo/redo positions. Long-s shrinking and A-with-stroke growth exercise both map
directions. This rejects a whole-piece erase/insert implementation that would
collapse internal anchors despite preserving visible text.

## Font tab and effect delivery (2026-12-01)

Canonical regressions cover mixed effect queries, explicit false, complete typing
patches, rejection of conflicting effective caps without publication, and undo. Fixtures
use only synthetic memory.
