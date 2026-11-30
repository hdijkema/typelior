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
