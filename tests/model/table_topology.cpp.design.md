# table_topology.cpp design

Core-only synthetic qualification of table split/join; no widget, clipboard or user
storage. Helpers resolve direct cell paragraphs, compare ordered topology including
stable IDs/widths/properties/text, and prove rejected edits preserve snapshot identity.

The main scenario creates unequal physical widths, horizontal/vertical spans,
bookmarks/REF and independent editors. It splits at a clean row, checks reparented
owners/rebased extents/unchanged paragraph records, an explicit empty gap and
selection tracking. Cross-table endpoint selections become inactive and return on
Undo. Late gap carets use append/removal maps; exact Undo/Redo restores identities.
Join recreates original coverage without text concatenation. Rejections include
first-row/crossing span, text/bookmarks/fields in the gap, mismatched widths/metadata
and combined rows beyond 64. Nested/direct-adjacent joins retain image resources.

A deterministic 240-step campaign cycles split/join, merge/refine and band edits,
validating the complete graph and exact topology Undo/Redo after each mutation.
Both editors reselect current owners; minimum edit/split counts prevent a campaign
that silently degenerates into no-ops. It does not claim physical input, general
DOCX compatibility, large-document performance or full platform qualification.

A further 40 split/join cycles inside the same parent cell retain an image attachment and exact gap Undo. Separate boundary tests reject oversized join and field-only gaps; cross-table endpoint selections are inactive until Undo reunites owners.
