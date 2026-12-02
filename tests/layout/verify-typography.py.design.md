# Independent book typography PDF inspection

verify(directory) reads actual production typography.pdf and typography.ppm from
an explicit test folder. pypdf inspects page size, embedded font descriptors,
ToUnicode and horizontal/vertical text matrix ratios 80% and 125%. Poppler checks
NFC-equivalent original text, including a combining grapheme, and independently
renders the PDF at 96 DPI. Pillow compares physical raster sizes, ink bounds and
mean RGB error against the production raster; no shaping code is reproduced here.

The verifier writes verification.json in the same isolated folder. Subprocess
errors and failed assertions return nonzero through the entrypoint. Dependencies
are test-only Python/Pillow/pypdf and Poppler on PATH, configured by the existing
optional CMake verifier setting. CTest requires the producer fixture first.
Word, accessibility, non-Windows and throughput equivalence remain unqualified.
