# row_fragments.cpp design

## Simple row continuation increment (2026-12-05)

Two owned native views share one source/session. Injected continuation clicks map to canonical UTF-8 offsets; six insertion/Undo cycles update both views and preserve the occurrence. Readonly rejects edits. Captures owned windows only; no OS physical-input/DPI certification.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

The final fixture explicitly requires the intended UTF-8 accent bytes and rejects
mojibake, independently of its source-text comparison. The owned screenshot is
inspected after the native run; source files are read/written explicitly as UTF-8.

## Cell paragraph links

The long cell paragraph now has keep-next/widow control and a kept two-line successor. Existing native continuation click/edit/Undo/read-only checks therefore qualify this source shape in two views.
