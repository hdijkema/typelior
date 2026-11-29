# Independent table PDF verification

Consumes only explicit build artifacts. pypdf checks page dimensions, exact cell
labels/Unicode and embedded fonts; Poppler rasterizes the generated PDF at 96 dpi.
Pillow compares all 24 cell text envelopes with the direct engine raster within
two device pixels, excluding grid borders, then checks physical top/left grid ink
separately. A JSON report records actual pages/cells and the qualified scope.

No engine/layout API is imported. This catches missing fonts/text, wrong cell
positions, missing borders and screen/PDF divergence; it does not establish Word
equivalence, logical tagged-PDF table semantics or advanced table behavior. Native
GUI capture and editing have separate tests. Failures propagate to CTest.
