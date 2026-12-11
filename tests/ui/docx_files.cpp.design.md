# tests/ui/docx_files.cpp

## Responsibility

Native smoke stage for the DOCX file workflow, implementing `Application::test_docx_files`. It uses a private folder under the system temporary directory, never a user document, preference or recovery store.

## Structure and internal flow

Saves the smoke document with `store_docx`, checks that *Save* became active and the title shows the clean file, edits the document and checks the asterisk, opens the saved file with `load_docx` and compares the content in reading order (independent of identities). It then checks that Open is a single history step, that the selection points to an existing paragraph, that typing works and the shared layout is published for the replaced document, and that two Undo steps restore the edited working document and Redo reapplies the opened one. A corrupt file must be rejected with the document unchanged. Finally the path state is cleared and the folder removed.

## API, ownership and failure behavior

Throws `runtime_error` on the first violated expectation so the smoke run fails with its stage name. The dialogs and the native file chooser are not exercised (they are modal OS/FLTK UI); `load_docx`/`store_docx` take an explicit accept policy for that reason. Layout waits are bounded by 10 seconds.

## Relationships and qualification

Called from tests/ui/application_smoke.cpp after the style pane stage. It covers the interaction of file actions with the shared layout session, views, history and fonts; headless contracts are in tests/model/docx_workflow.cpp. Windows only.

## D2 correctness increment

Native regression now distinguishes ordinary Undo from Undo of Open, verifies the filename and direct Save state, exercises direct Document Undo/Redo outside Application::execute, reassociates through Save As, and checks that original file bytes remain intact. Those direct calls also cover the observer route used by widget keyboard history.

The dedicated docx_test entry creates a synthetic unequal-width table, waits for current layout and runs the same DOCX/history assertions independently of the wider smoke campaign. CTest registers typelior-docx-native with a 45-second bound and serial native execution. This does not bypass the wider smoke test or change its timeout.

## Partial-file safety

A generated numbering feature triggers the actual approval path with a known
bundled font. Decline preserves the document. Approved omission clears the file
association and disables Save; Save As writes a new file while the input bytes
stay unchanged. The shared ZIP helper creates no dependency on external documents
or Word. Tests run only in isolated application smoke state.


## Redo diagnostic (2026-12-09)

The synthetic Open/Undo/Redo assertion includes expected/current source text and history labels on failure, to investigate an intermittent native workflow failure rather than attributing it to a layout change without evidence. Only test-generated text is included; user content is never read. Repeated serial qualification is recorded in QUALITY.md.

## Native fixture input isolation (2026-12-09)

docx_test now owns a NativeEvents input boundary, preventing unsolicited physical keys/mouse from editing the synthetic fixture while timers/layout/native paint run. The same wrapper exercises actual link modal Cancel/OK/unlink/Undo before the original strict DOCX workflow. Source/history diagnostics remain on Open/Redo failure.


## Single-level lists (2026-12-09)

The isolated DOCX wrapper additionally drives test_numbering before its existing document workflow, restoring all synthetic edits first. NativeEvents remains test-process-only and never blocks normal application input.


## Partial-file fixture after semantic numbering

The partial Open/Save protection case uses unsupported East Asian kinsoku paragraph
rules. Its old numId pointed to a nonexistent numbering part, which is now correctly
malformed rather than a generic unimplemented property. Missing-list-package
rejection is retained in the independent DOCX contracts; loss approval remains a
separate valid-file scenario.


## Explicit ligature policy (2026-12-09)

The isolated DOCX wrapper additionally runs the actual ligature modal probe after hyperlink/list probes, with the same test-owned NativeEvents boundary and source restoration.


## Host note formatting regression (2026-12-10)

The real Application DOCX probe now imports synthetic footnote/endnote graphs and drives the registered selection callback/ribbon/status path. Native Ctrl+A, bold/alignment, Undo/Redo, typing and native Enter/Undo run inside each note. Main source/style remains unchanged; Save As/reopen must retain each note text, bold span and alignment. The original host guard reproduced the reported error despite passing standalone widget tests. No user file, preferences, clipboard or external application is accessed.


## Header/image integration

The real Application workflow now includes a synthetic imported header with two images. Native Ctrl+A, ribbon Bold/alignment, typing and Enter/Undo remain inside the header; body text stays intact. Save/reopen must preserve header text, formatting and both image owners.


## Memo integration qualification

The real application smoke workflow opens a synthetic first-page frame, queries the ribbon context, selects/replaces/formats frame text, then Save/Open verifies text and effective bold appearance. It runs with isolated test data and never loads the private acceptance document.


## Book compatibility increment (Windows profile qualified)

The actual Application path additionally selects/formats/replaces an owned footer, saves/reopens and checks text/bold ownership through the host adapter. It uses synthetic owned files, local events and no user settings/clipboard.

The footer fixture is a fresh independent document exported to an owned source
file and opened through the host. It must not pass a modified live checkpoint
back to replace_document: imports require fresh identities at the live frontier.


The existing owned Application workflow also runs the real local-control Cancel/OK/Undo test; no user input, preference or external service is involved.
