# verify-table-headers.py design

pypdf independently counts header/data text; Poppler and Pillow compare exact header strips across pages for PDF and direct raster. No Word installation or user document is used.

The host owns regression evidence; this change adds no external dependency. See engine docs/TABLE-HEADERS.md and Typelior docs/TABLE-EDITING-PLAN.md for ownership, limits and qualification.
