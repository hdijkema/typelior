# Canonical row/column deletion

The core-only executable exercises all first/middle/last row and column deletions
on labeled 3x3 tables. It checks row-major stable IDs/text, corresponding neighbor
mapping for two independently registered views, untouched selections, checkpoint
import, Undo/Redo, invalid indices and rollback of a compound failing edit.

A separate nested fixture owns a child table, bookmark/field, external REF,
image resource and linked text-frame flow. Deleting its parent row removes the
ownership closure, keeps frozen snapshots readable and makes external references
unresolved. Undo restores resources and exact nested cursor offsets. Last-band
removal exits to the parent story, retaining a surrounding outer table. Invalid
body context publishes nothing. No fonts, GUI, files, real recovery store or native
clipboard are involved. Serialization/recovery and actual GUI commands have
separate host tests; this scenario does not qualify resizing or row splitting.
