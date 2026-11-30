# Actual mixed-character layout/output fixture

Loads twelve pinned local Liberation faces, creates body text with regular, bold,
mono italic, large Sans bold and decomposed cafe-accent text in bold italic. A cell
also mixes default and Sans text. The actual engine must resolve exact face bytes,
font sizes, enlarged line metrics, glyph runs and styled-word selection/hit ranges.

The production renderer exports characters.pdf and direct.ppm to an explicit
isolated directory. No PDF/layout is reconstructed in a test. verify-characters.py
independently checks fonts/point sizes/Unicode and Poppler raster ink. Font names
and SHA256 are verified during configuration against the host resource manifest.
This fixture declares a small supported profile, not Word or platform parity.

A separate synthetic tab/trailing-space fixture verifies that unpainted characters
still contribute their authored size to line metrics and caret/selection height.
