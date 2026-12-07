# Design: verify-row-heights.py

## Row heights (2026-12-04)

pypdf independently checks exported text/page count; Poppler rasterizes PDF and Pillow compares a blank band below the exact row against direct RGB. Hidden nested ink/borders must not leak into that area. Explicit isolated artifact directory only.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan).
