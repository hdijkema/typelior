# Atomic note-reference model qualification

The isolated synthetic executable uses public Document/Edit/TextEditor and the real
checkpoint codec. It owns no GUI, external clipboard, user store or real DOCX input.

Scenarios qualify two source-addressable sides of a U+FFFC note atom, Shift/ordinary
motion, selected text, Backspace/Delete, selection replacement and explicit removal.
Two independent editors and a note-content live range must follow deletion/Undo
with exact note IDs/content and unchanged retained snapshots. Plain copy/paste is
literal UTF-8, not rich note cloning; erasing a pasted literal must not delete an
actual note.

Prepend/Extend neighbors verify document-tailored boundaries separately from
untailored Unicode behavior. Paragraph splits on either side, join, case byte maps
and typing retain reference positions. Adjacent notes, mixed Ctrl+A across tables
and nested cell clearing test the common ownership closure without offset drift.
Recovery tests v28 exact roundtrip and downgraded/truncated/duplicate/unknown records;
malformed markers/anchor affinity, partial UTF-8 edits, rollback/ID reuse and caller
bookmark name collisions must reject or preserve outside state appropriately.
A synchronized worker validates immutable snapshots during repeated removal/Undo.

Managed DOCX export/reopen now preserves actual source atoms and owned bodies; literal U+FFFC plus a combining mark remains plain text with no invented note. No note number/layout/PDF/native
note-context or rich clipboard claim follows from these headless checks. Size/DPI,
physical input and long-running multi-window qualification remain roadmap gates.
