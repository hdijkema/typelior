# Canonical book typography tests

This headless executable consumes turjan::core and fails with a concrete diagnostic
when a character contract changes. It owns a synthetic Document/TextEditor; no
fonts, widget thread, disk store or user files are involved.

The main sequence formats one combining grapheme in UTF-8, queries all five values,
checks mixed selection, immutable earlier snapshots and exact Undo/Redo. It then
sets caret-only pending formatting, inserts through TextEditor and validates
authored values. Invalid scales/tracking/policy/threshold must reject without a
partial revision. Parent/child definitions prove inheritance versus explicit zero;
complete character_patch roundtrip prevents typing copies from losing properties.

CMake registers typelior-character-typography in both host/source and standalone
core-only model suites. Geometry/native behavior is covered in the separate layout
and viewport fixtures, not inferred from this test.
