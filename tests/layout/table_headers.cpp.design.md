# table_headers.cpp design

Three-page two-row header fixture verifies source uniqueness, occurrence flags, styling/edges, hits/selection, orphan and impossible-fit guards, and emits PDF/PPM evidence.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for ownership, limits and qualification.

Additional fixtures cover merged/rotated/nested repeated headers, all-header table
placement and keep-with-next introductions near page boundaries. The test restores
the simple fixture before checking explicit impossible-fit rejection.

## Table flow and insertion increment (2026-12-05)

Fitting kept table moves whole; oversized table retains repeated headers; preceding keep-with-next reserves the whole feasible table. Export both cases independently.
