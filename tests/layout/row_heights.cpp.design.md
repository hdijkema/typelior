# Design: row_heights.cpp

## Row heights (2026-12-04)

Synthetic min/exact/nested cases verify fixed versus growing geometry, overflow reporting, retained hidden text, clipped nested borders/lines/selection/hit/ink, Undo/Redo and span deficits restricted to flexible rows. Write independent PDF/direct-raster proof artifacts.

## Table sections 1.2/1.3: sizing and cell geometry

Pinned-font cases verify logical row geometry through spans, percent resizing with parent width, RTL owner locations, independent margins and intrinsic content widths.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan).
