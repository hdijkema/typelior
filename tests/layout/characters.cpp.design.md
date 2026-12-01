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

## Managed styles, SDK 0.3

An additional named-style body/cell fixture updates its definition from 11 to 22 pt, verifies old layout immutability and all new shaped sizes, and writes named-style.pdf through the production renderer.

## Compact Font group and appearance

An actual fixture paints double underline, strike, RGB ink/highlight and sub/super
runs, writing production PDF/RGB. Checks retain canonical script geometry and actual
colored pixels. No test-only renderer reconstructs successful expected output.

## Font tab and effect delivery (2026-12-01)

A pinned-font synthetic document outputs all 18 underline patterns, distinct underline
ink and all four glyph paint effects. Caps are compared to actual uppercase glyph
IDs/advances while original variable-width UTF-8 remains unchanged. Small-cap sizes and
zero-width hidden carets/no painted runs are checked. PDF and RGB artifacts feed
independent inspection.
