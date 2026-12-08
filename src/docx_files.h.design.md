# docx_files.h

## Responsibility

The headless file-workflow contract between Typelior and the optional `turjan::docx` component: reading and atomically writing DOCX bytes, opening a file into the live document, saving the current content, and summarizing coverage issues. It contains no widgets, dialogs or FLTK headers; the user decision about unsupported features is a callback.

## Structure

`AcceptOmissions` is a plain `std::function` that receives unsupported issues and returns whether to continue. `read_docx_file` and `write_file_atomically` handle bytes only. `open_docx` and `save_docx` combine them with `import_docx`, `Edit::replace_document` and `export_docx`. `describe_issues` formats one issue kind for display.

## API, ownership and failure behavior

All functions run on the owner thread of the `Document` and are synchronous; the bounded 64 MiB package size limits the stall, but a very large file still blocks the window. Opening never modifies the file and changes the document only in one undoable edit; decline, I/O failure, malformed package and revision conflict leave the document and its history unchanged. Saving never changes the document; the destination is replaced only after a complete write. Errors surface as `runtime_error` (I/O), `invalid_argument` (malformed or oversized content) or `RevisionConflict`; the application layer owns translation and dialogs. Declining is a normal `nullopt` result, not an error.

## Relationships and qualification

`src/main.cpp` (Application::load_docx/store_docx) and the file menu call these functions with an `AcceptOmissions` that shows the report dialog; tests pass a fixed policy. Engine contract: `Edit::replace_document` and `DocxOptions::first_id` (turjan-docengine docs/DOCX-PROFILE.md). Covered by tests/model/docx_workflow.cpp (headless) and the native application smoke test. Windows is the qualified platform; fsync durability, non-ASCII network paths and very large files are not qualified.

## D2 correctness increment

The Save contract includes RevisionConflict when an approval callback changes the document. That callback's edits remain intact; no output destination is changed by the rejected save.

## Issue summary contract (2026-12-08)

describe_issues accepts an optional synchronous borrowed translator. Known diagnostic codes and XML QNames map to English message IDs; translated headings retain their technical code in brackets. Counts and up to three distinct details per group survive. Unknown values remain verbatim; source documents and files are untouched, and translator exceptions propagate.
