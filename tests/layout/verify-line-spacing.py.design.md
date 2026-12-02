# Independent line-spacing PDF verifier

verify(directory) reads actual PDFs and production rasters from the explicit fixture
folder. Poppler word bounding boxes measure the distance between two identical
glyph runs; this is compared to the producer's declared rule expectation, without
reimplementing shaping. pypdf checks embedded fonts/ToUnicode. Poppler independently
renders every rule at 96 DPI and Pillow compares pixels, including exact clipping.
verification.json records measurements/errors. Failed assertions/subprocesses fail
the test. Dependencies are test-only and the generator fixture must run first.
This does not capture Word or qualify physical-input/platform performance.
