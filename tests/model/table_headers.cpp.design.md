# table_headers.cpp design

Synthetic prefix tests exercise no-op/rollback, merge crossing rejection, band edits, refinement, split/join and Undo without GUI or persistent state.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for ownership, limits and qualification.

## Table flow and insertion increment (2026-12-05)

Keep rule no-op/history and split/join preservation complement prefix tests.
