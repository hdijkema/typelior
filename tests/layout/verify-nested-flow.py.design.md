# Independent nested continuation output validation

Accepts an explicit generated artifact directory. pypdf checks parent/data text
once and child/outer repeat headers once per occurrence page. Rotated exact cells
wrap source identifiers, so their conservation comparison removes layout whitespace.
Poppler independently rasterizes page two; Pillow compares the nested header color
and blank page margin against the direct Cairo raster. No source geometry assertions
are reused as the sole output proof. Requires Pillow/pypdf and pdftoppm on PATH.
