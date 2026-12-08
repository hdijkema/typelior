# table_headers.cpp design

Two test-owned real FLTK views repeatedly edit a continuation header, verify one source and all copies, Undo and stable scroll occurrence, reject readonly mutation and save a capture. No user windows, recovery or clipboard are used.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for ownership, limits and qualification.

## Synthetic input isolation (2026-12-08)

The fixture now uses the existing NativeEvents process-local dispatcher boundary,
like the other native editor contracts. Native focus/paint still run, while
unsolicited desktop pointer/key input is not delivered as an extra user action
inside this automated two-view scenario. A selection failure reports its actual
byte offset and click count. This follows an intermittent initial click failure;
it is test-harness isolation, not a change to production repeated-header behavior.
No weaker source-position, edit/Undo or scroll assertion is introduced.
