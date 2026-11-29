# Canonical structure workflows

The executable uses only public installed/source fltk-writer::core APIs. It replaces
the earlier research sidecar with actual snapshot-owned stories/blocks/objects.
All text and page contexts are synthetic; no user files, FLTK or Word are needed.

ordering_and_ranges deliberately interleaves paragraph allocation across body/cell/
box stories. It verifies mixed paragraph/table ordering, valid cell split/join,
body joins across registry gaps and story-aware REF. Cross-story ranges/joins and
joins across tables fail without publication. Plain REF across an intervening table
currently rejects explicitly rather than losing cell content silently.

deletion_and_history builds a table containing an anchored two-frame flow with a
nested note/image. It checks shifted attachment, used-anchor protection, closure
deletion, missing external targets, exact old/late live-range restoration and per-
frame PAGE occurrences. Removing a tail removes the whole flow, not its shared text
twice. Frozen snapshots remain independently valid after all later operations.

validation_and_publication checks aborted ID nonreuse, duplicate ownership, linked
cycles, wrong cell count and own-story frame attachment. A background reader
validates published snapshots while the owner inserts tables and runs undo/redo.
Explicit exceptions make assertions effective in Release; the CTest has a timeout.
These are model/history tests, not evidence of rich-object layout or a table editor.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
