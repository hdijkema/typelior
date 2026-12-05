# table_headers.cpp design

Two test-owned real FLTK views repeatedly edit a continuation header, verify one source and all copies, Undo and stable scroll occurrence, reject readonly mutation and save a capture. No user windows, recovery or clipboard are used.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior docs/TABLE-EDITING-PLAN.md for ownership, limits and qualification.
