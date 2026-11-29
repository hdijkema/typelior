# Independent paginated PDF verification

pypdf inspects actual page dimensions, embedded fonts and ToUnicode. Poppler
extracts text and line bounding boxes and renders every page. Expected counts are
four pages with 55/55/51/1 extracted lines, 80 Alpha/office tokens and 80 unchanged
decomposed Cafe+accent sequences. These are pinned basic-profile regression
observations, not Word-approved geometry. Cairo is not used to verify its own PDF.

Pillow compares each of the first page's 55 line regions against the direct raster
with two-pixel ink-envelope tolerance at 150 dpi. Overall antialiasing difference
is reported rather than used as a white-space-dominated similarity gate. All four
PDF pages were visually inspected. verification.json and PNGs stay in build.
Tagged PDF, arbitrary complex-script extraction, Word parity and performance are
not established by this bounded artifact check.
