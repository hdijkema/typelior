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

## Missing-face regression

Always construct four explicit FontSynthesis combinations over the pinned regular
Liberation Serif outlines. Synthetic bold must increase canonical advances. Export
four distinct style/size samples; when Century is installed, also resolve/export
its actual family through FontCatalog. Report century=1 only for actual coverage.
The original real-face fixture requires no synthesis on its four actual faces.
A same-size single-glyph fixture must gain at least 10% ink for bold and change
outline pixels for italic, isolating real painting from labels/advance changes.
No Office/Word process or font installation is required; absent Century is not
misrepresented as tested. The forced fallback fixture still runs on that machine.

The resource fixture also calls FontCatalog.load before retaining a family and
requires unchanged generation, proving preview loads cannot invalidate document
layout. The returned owning resource is usable independently of catalog retention.

## Style-pane and raster qualification (2026-12-02)

The explicit font probe writes an exact Times New Roman 12pt synthetic sample to PDF and grayscale/LCD-RGB PPM at 100/125/150/200 percent DPI, all from one retained layout. Missing Times skips only that optional comparison; standard system-resource checks still run. These artifacts are not a Word pixel-equivalence assertion.


## Note-part integration (2026-12-10)

A marker-only OS family/italic face is retained through ensure_document and must render before any ordinary source uses that face. This catches omissions in the new authored marker resource path without controlling user windows.
