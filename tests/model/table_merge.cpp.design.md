# table_merge.cpp

Synthetic core-only tests qualify rectangular merge/split, shared-grid refinement,
coverage closure, crossing band edits, partial owner removal and exact Undo/Redo.
Retain paragraph/bookmark/REF/image/nested-table identities, immutable snapshots
and an independent editor's tracked text range. Split content stays top-left;
foreign/malformed/overflow/unsupported refinement cases reject without publication.
A deterministic 120-operation mixed campaign validates every published graph and
its Undo/Redo and requires enough actual mutations. Its row/column alternatives
keep the campaign from degenerating into only no-ops; no acceptance assertion is
weakened. No GUI, clipboard or user files are used.

Additional navigation checks qualify Tab skipping covered coordinates, entering
an owner whose first block is nested, and the cell-to-table Select All progression.
