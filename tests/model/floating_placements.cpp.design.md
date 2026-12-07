# Floating placement model contracts

A synthetic document owns body bookmarks, immutable one-pixel image data, a table
inside a text-frame story, a linked frame and a footnote. Move/reanchor a frame and
image through the public Edit API and verify unchanged content/pixel/flow IDs,
retained snapshots, equal-value no-op, one Undo and Redo. Catch invalid proposals
inside the same transaction, including anchors in own/descendant stories, ranges,
unknown IDs, invalid size/wrap and footnotes; the valid private draft and published
snapshot must remain unchanged. No GUI/layout/network/user data is involved.

This executable consumes turjan::core and is registered by the host model project.
It qualifies canonical placement only; PDF, wrapping, native dragging and DOCX
mapping are not exercised by these model assertions.
