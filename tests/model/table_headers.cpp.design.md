# table_headers.cpp design

Synthetic prefix tests exercise no-op/rollback, merge crossing rejection, band edits, refinement, split/join and Undo without GUI or persistent state.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior docs/TABLE-EDITING-PLAN.md for ownership, limits and qualification.
