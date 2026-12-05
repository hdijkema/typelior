# verify-row-fragments.py design

## Simple row continuation increment (2026-12-05)

Independent pypdf text extraction checks every UTF-8 line once and repeated headers/short-cell text. Poppler and direct raster checks require visible data and no ink outside page body. No live Word parity is claimed.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.
