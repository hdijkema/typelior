# docx_actions.cpp

## Responsibility

Application-level DOCX actions behind the File menu: choosing files, confirming a replacement, asking about unsupported features, updating title, menu and status. It implements `Application` members declared in application.h and holds no document logic; opening and saving are delegated to docx_files.h.

## Structure and internal flow

`open_docx_dialog`: native chooser (`Fl_Native_File_Chooser`) -> `confirm_replace` for a non-blank document -> `load_docx`. `save_docx_file(choose_path)`: reuse the known path, or choose one (the OS confirms overwrite; a path that only gained the `.docx` extension is confirmed again) -> `store_docx`. `load_docx` clears pending typing state, calls `typelior::open_docx` with an `AcceptOmissions` callback and a prepare hook that loads fonts for the imported snapshot (`font_catalog().ensure_document`, `sync_font_resources`) before the document is replaced, then records path, saved revision, status note and last folder. `store_docx` mirrors that for saving. `confirm_omissions` shows the unsupported features grouped by code in a modal text view; OK continues without them. `update_title` shows `Typelior | file.docx`, with an asterisk when the revision differs from the last open/save; `update_docx_menu` activates *Save* once a path is known.

## API, ownership and failure behavior

Everything runs on the GUI thread, synchronously. Dialog decisions are `bool` results; declining is not an error. Failures surface as translated alerts through `report_file_error`; automated smoke runs rethrow instead of blocking in an alert and never show the dialogs (`confirm_*` return a fixed answer there). The text buffer of the omission dialog is declared before the dialog so the display never outlives it. The folder preference stores only a directory. The status note and `docx_path_` live in memory; nothing is persisted about the file except that folder.

## Relationships and qualification

Called from the menu items created in main.cpp; uses property_dialog.h, presentation (translation), docx_files.h and the font catalog. tests/ui/docx_files.cpp drives `load_docx`/`store_docx` with real files in the native smoke; the native chooser and the modal dialogs are not automated. Windows is the qualified platform.

## D2 correctness increment

Successful Open resets typing format/group only after import acceptance and publication. Failed/declined Open no longer clears pending formatting pre-emptively. The document observer clears unsafe paths at replacement boundaries; Open/Save As associate the successful destination afterwards. Ordinary Save stays inactive when a replacement history boundary requires Save As.

## Partial import never acquires the original save destination

An approved import containing unsupported omissions clears docx_path_ and the
saved revision, disables ordinary Save and reports Save as DOCX. Save As can
write a separately chosen destination. An information-only/complete import keeps
its path normally. Approval to inspect a partial document is not approval to
silently replace the original. Existing revision checks and atomic file writes
still apply. Native docx_files tests exercise declined/accepted partial Open,
Save disabled, separate Save As and original-byte preservation.

## Translated omission report (2026-12-08)

confirm_omissions supplies Presentation::tr synchronously to describe_issues. The report retains technical codes and counts; the existing strict import/export and explicit approval/cancel behavior remains authoritative. No unsupported feature becomes supported through a translated label.
