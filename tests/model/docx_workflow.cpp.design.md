# tests/model/docx_workflow.cpp

## Responsibility

Headless contract test for src/docx_files.cpp: the DOCX open/save workflow without widgets, display or user data. All files live in the output folder given on the command line.

## Structure and internal flow

`write_open_roundtrip` saves a synthetic document (Unicode, bold span, table, trailing paragraph), opens it into a live document with tracked selection, compares content in reading order, checks the single "Open DOCX" history entry, Undo/Redo, the restored selection and a roundtrip of the opened state through `encode_checkpoint`/`decode_checkpoint` including the ID frontier. `unsupported_policy` builds a stored (uncompressed) ZIP by hand with an unsupported numbered paragraph: a declined open leaves document and history untouched, an approved one applies the omissions; a document with a field refuses to save when declined and writes when approved. `failures_leave_things_intact` covers garbage and missing files, an oversized file, a failing prepare hook, a blocked temporary path that must leave the existing destination unchanged, and a successful atomic replace.

## API, ownership and failure behavior

Exit 0 on success, 1 with the failing message otherwise. The hand-written ZIP uses stored entries and a computed CRC-32 so exact XML can be authored without an archive library. The oversized file is created by resizing, which may be sparse.

## Relationships and qualification

Links typelior-docx-files and typelior-recovery; registered as `typelior-docx-workflow-model`. Engine-level replacement and identity rules are tested in turjan-docengine `tests/document.cpp`; real Word packages in `tests/docx`. Windows is the qualified platform.

## D2 correctness increment

An omission-approval callback edits the document during Save. The old snapshot must cause RevisionConflict before writing; the preexisting output bytes and callback's newer text are both retained.

## Outline regression

outline_roundtrip authors base/derived styles, checks inherited heading and
explicit body override with Undo, then verifies DOCX and conditional v22 recovery.
Byte-stable re-encoding and malformed/out-of-range rejection prevent metadata
loss. Shared synthetic ZIP construction now lives in ../docx/fixtures.h so native
and model omission-policy cases exercise the same file shape.

Explicit body level 9 is checked across DOCX both as a derived named-style
override and as a direct paragraph override of an inherited heading. Suppressing
redundant default XML must not cause either form to inherit the heading again.

## Signed values and readable loss reports (2026-12-08)

signed_indents checks exact import, strict save/reopen, checkpoint decoding and Undo retaining negative left/right/first-line values; negative paragraph spacing rejects. readable_reports checks severity separation, grouped counts, known human labels, optional translation and untouched unknown details. Both use synthetic state and explicit temporary files, never the private corpus.

## Contextual inheritance/recovery/DOCX (2026-12-09)

The fixture tests true in a base, explicit false in a derived style, absence inheriting true, atomic Undo, direct false DOCX reopen and exact conditional recovery bytes. Malformed boolean bytes reject. Default recovery roundtrips without selecting v23. Temporary synthetic files are isolated.


## Default-byte preservation (2026-12-09)

An ordinary root-style DOCX import must not manufacture an explicitly authored contextual false; this prevents unrelated imports from unnecessarily selecting recovery v23.

## Link recovery and strict DOCX (2026-12-09)

Synthetic two-mail-link state, mixed appearance and tooltip data pass through host recovery bytes and strict file save/reopen. Interior typing/Undo retains targets; truncated v24 data rejects. Tests use explicit temporary outputs.
