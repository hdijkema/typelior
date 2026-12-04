# table_selection.cpp (model tests)

Core-only synthetic documents exercise normalized/reversed cell rectangles,
row/column expansion, TSV extraction, independent editor state, recursive character
formatting, content-clear versus topology-delete, multi-band removal and Undo.
Nested tables, attached image/field cleanup, frozen resources and cross-owner
rejection use stable IDs and exact canonical assertions. Property edits check
metadata retention, equal no-op and invalid-input rollback. No display, OS
clipboard, patient data or recovery file is accessed. This does not qualify
merged spans, rich clipboard formats or full Word table parity.

## Merge/split preparation (2026-12-04)

Add pure forward/inverse grid-address roundtrips for every cell, absent foreign owners, invalid indices, zero dimensions, overflow and incomplete cardinality. Assert that queries retain exact snapshot identity. Existing clear/format/history assertions still exercise the changed engine call sites.
