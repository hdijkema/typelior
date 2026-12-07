# Independent nested-row PDF proof

Read only the explicit test artifact folder. pypdf checks every numbered UTF-8
source line and final marker once in all four two/three-level/vertical-span PDFs.
Every data page must carry each native header level exactly once. A bounded
15-second Poppler subprocess renders page two; Pillow checks actual ink and a
white region below the body in both direct engine raster and independent PDF
raster. No test implementation pagination helpers are imported.

Assertion/IO/subprocess failure makes CTest fail. Outputs are owned generated
rasters only. This proves source conservation, header policy and basic bounded
ink, not pixel identity, semantic accessibility or exact Word pagination.
