# Independent PDF inspection and raster comparison

verify reads the produced file with pypdf and requires two physical pages with
the authored A4 dimensions. Every referenced font needs a ToUnicode mapping and
an embedded font program, including descendant CID fonts. Poppler independently
extracts text and renders page PNGs. Combining scalars must survive unchanged;
Hebrew preservation is checked separately after removing extractor-added layout
spaces/bidi controls, not misrepresented as exact copy/paste fidelity.

Pillow opens the direct PPM and compares it to the Poppler PDF rendering at the
same 150 dpi. The synthetic four-color image centers must match exactly. Each text
band's thresholded ink bounds may differ by at most two pixels; a large white
page cannot conceal a displaced line. Mean absolute channel differences are
reported without claiming a general perceptual metric. Visual inspection of both
PDF pages and direct raster complements the checks.

Output verification.json records actual results/limits. The script launches only
local reader commands with structured arguments and operates on the explicit test
artifact directory. There is no Word, user document or network requirement. Python
Pillow/pypdf and Poppler are verification tools, not application dependencies.
