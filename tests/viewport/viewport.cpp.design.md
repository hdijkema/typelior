# Native application/engine scenario

Constructs a synthetic multi-page document through public APIs, one background
LayoutSession and independent FLTK view state in two windows. Deadline-bound
polling drives the real event loop. Checks cover pre-cancellation, rapid revision
replacement, stale-hit rejection, live selection mapping, undo, page setup, missing
style diagnostics/recovery, 400% zoom and bounded tile bytes, scrolling and
survival after another view is destroyed. It requests/join-cancels a pending worker.

The same current LayoutResult supplies the captured native viewport and the PDF.
geometry.json records the logical page rectangle, first-page physical line boxes,
zoom DPI and window dimensions; verification is in verify-screen.py. All outputs
are explicit temporary/build paths. The optional screenshot does not touch user
documents/settings. Assertions test behavior, not private cache implementation.
A two-second cooperative-shutdown fixture is not a general latency benchmark.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
