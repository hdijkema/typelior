# docx_files.cpp

## Responsibility

Implementation of the DOCX file workflow declared in docx_files.h. It owns the policy order (strict first, ask only when the engine reports unsupported features) and the atomic file replacement.

## Structure and internal flow

`open_docx`: read the bytes, read the ID frontier and revision, run a strict `import_docx` with `first_id` set to the frontier. On `DocxUnsupported` the callback decides; if approved, frontier and revision are read again (a modal dialog may have run) and the file is imported with `allow_unsupported`. The optional `PrepareImport` hook sees the imported snapshot (the application loads fonts there; a throw aborts the open). `Document::edit(revision, ...)` then runs `Edit::replace_document`, so a change since the import throws `RevisionConflict` rather than overwriting it. `save_docx` exports one immutable snapshot strictly, optionally again with omissions, then calls `write_file_atomically`, which writes `<name>.typelior-tmp` and renames it over the destination. `describe_issues` groups issues by code with a count and at most three distinct details.

## API, ownership and failure behavior

The functions hold no state. The temporary file is removed on every failure path; a crash between write and rename can leave a stale `.typelior-tmp`, which the next successful save overwrites. There is no fsync, so power loss right after a save can still lose the new file, but never leaves a half-written destination. Imported identities start at the frontier, so the replaced document's history stays valid and no ID is reused. Large imports run on the calling thread; moving them to a worker would use the engine stop token and an immutable snapshot.

## Relationships and qualification

Uses turjan::docx only. tests/model/docx_workflow.cpp checks open/undo/redo, declined and failed opens, atomic save over an existing file, cleanup of the temporary file and omission reporting. Unqualified: other platforms, files on network shares, and files that another process holds open during the rename.

## D2 correctness increment

After any modal omission approval, save_docx verifies that its exported immutable snapshot is still current before touching the destination. A change during approval throws RevisionConflict: existing bytes remain intact and the caller cannot falsely mark the newer state saved.

## Readable issue grouping (2026-12-08)

The local constexpr code/QName table supplies readable headings/details for the currently reported spacing, inline, columns, ligature, numbering and header/footer cases. Grouping and severity filtering precede display; duplicate heading/detail text is suppressed. Only table matches invoke the optional translator, so arbitrary source details cannot accidentally become message IDs. The mapping does not change import acceptance or omission consent.

## Contextual spacing qualification (2026-12-09)

The new unsupported legacy same-style table compatibility code/detail maps to a readable translated heading while retaining its technical code, count and explicit omission decision.

## Note policy/appearance increment (2026-12-09)

describe_issues names note-format, note-start, note-restart, note-position,
note-property and the informational Word footnote-position alias. Conversion
continues through existing strict/explicit-loss workflow; settings support cannot
silently admit actual note references/parts.


## Note-part integration (2026-12-10)

New note profile diagnostics are grouped with readable/localized labels for missing markers, custom rules/marks, extra content, note tables/secondary stories and unreferenced bodies. Import safety and Save As policy are unchanged.
