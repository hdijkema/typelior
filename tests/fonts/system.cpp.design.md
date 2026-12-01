# Explicit installed-font integration proof

The app's native-test build exposes --font-probe OUTPUT before Application is
constructed. It reads OS font resources and writes synthetic PDF/PPM/report files
only under OUTPUT. It opens no default recovery store, user document or clipboard.

The fixture discovers names, loads four real Arial (or alternate standard Windows
family) faces and feeds them to an existing LayoutSession. It checks current
snapshot publication, same-revision resource replacement and rejection of an empty
replacement without losing usable output. The original immutable result remains
retained across document/resource updates. Four authored sizes/styles are rendered
through production PageRenderer. When Bahnschrift is installed, an explicit wght
instance must change glyph ink and is exported through the same pipeline.

The report records actual discovered family count/name and whether variable
coverage ran. A missing variable font is not reported as a successful variable
test. The bounded wait has a deadline; failures return nonzero to CTest. Independent
text/font/size/raster verification lives in [verify.py](verify.py.design.md).
The separate --system-font-smoke app test invokes the real Home font selector and
checks that current layout retains the selected Arial resource, not a fallback.
