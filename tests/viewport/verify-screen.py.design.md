# Independent native screen/PDF check

Read actual viewport geometry and FLTK screenshot. Determine physical image scale
from the window dimensions, render the first PDF page independently using Poppler
at the corresponding DPI, and crop the actual page from the screen capture.
Compare ink bounds in each non-overlapping canonical line box within three device
pixels. At small preview zoom, padded boxes would include neighbouring lines;
non-overlapping boxes preserve the intended comparison. No tolerance is applied
to changing logical page/line counts in the native producer.

pypdf additionally checks page count and embedded font/ToUnicode resources;
pdftotext checks title and 80 exact combining sequences. Save reference PNG,
screen-page crop and verification.json in the explicit artifact directory.
Requires a real display producer plus Pillow/pypdf/Poppler. It does not establish
Word equality, general script support or long-document performance.
