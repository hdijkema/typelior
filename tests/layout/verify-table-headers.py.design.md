# verify-table-headers.py design

pypdf independently counts header/data text; Poppler and Pillow compare exact header strips across pages for PDF and direct raster. No Word installation or user document is used.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for ownership, limits and qualification.

## Table flow and insertion increment (2026-12-05)

pypdf confirms kept row labels all move to page two, while oversized kept table retains searchable headers on three pages.
