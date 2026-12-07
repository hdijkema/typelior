# Installed native viewport scenarios

This display-dependent project exercises the public installed paged-view and
renderer components, using only synthetic documents and explicit build artifacts.
See [the component contract](../../../fltk-writer/docs/VIEWPORT.md).

Supply `CMAKE_PREFIX_PATH` with the installed writer (built with paged view), FLTK,
utf8proc, HarfBuzz, UniBreak and FreeType SDKs. Set `FriBidi_ROOT` and `CAIRO_ROOT`
to the qualified SDKs. For example, from Typelior:

```bat
cmake -S tests/viewport -B build/viewport -G "Visual Studio 17 2022" -A x64 [SDK options]
cmake --build build/viewport --config Release
ctest --test-dir build/viewport -C Release --output-on-failure
```

The native executable opens/closes actual test windows and checks independent
scroll/zoom/selection, 400% tile bounds, current-revision hits, worker cancellation,
undo/page setup, error recovery and surviving another widget's destruction.
It writes `artifacts/viewport.png`, `viewport.pdf` and `geometry.json`.

Set `TYPELIOR_VIEWPORT_VERIFY_PYTHON` to a Python with Pillow/pypdf and put Poppler
on PATH to add the independent verifier. It checks embedded fonts/Unicode, 80 exact
combining sequences and first-page screen/PDF ink envelopes in 55 non-overlapping
line boxes within three device pixels. Its `verification.json`, `screen-page.png`
and `pdf-page.png` remain alongside the capture. This qualifies an initial Windows
body-text fixture; it makes no Word equivalence or long-document performance claim.

The native-repaint test additionally records actual window clips and compares
partial rendering to a forced full repaint pixel for pixel. It covers retained
pending pages with stale hits disabled, local typing/tile reuse, offscreen and idle
no-ops, blinking/selection, wrapping/deletion/history and glyph/page dimensions.
It also inspects actual light/dark/pale selection colors, contrasting glyphs and
selection clearing; selection-light.png, selection-dark.png and selection-pale.png
are written under the explicit build directory. No user clipboard/recovery files participate. This is
incremental painting; the engine still performs complete background layout.

Recorded [results](results.json) identify the actual platform and qualified scope.

## Initial tables

The existing four-test suite now covers table host insertion, Tab/Shift+Tab, Enter,
cell-local Ctrl+A, process-local text clipboard 0, column-preserving Down and
remove/undo. Repaint compares partial/full images after grid insertion, row growth,
selection, removal and history. Blink checks distinguish external whole-window
exposure from required local child paints. Run native suites sequentially on a
Windows display; mandatory tests never touch system clipboard or normal recovery.

## Nested-row qualification (2026-12-07)

The serial nested-row UI fixture consumes installed SDK 0.19.2/writer 0.1.14. It edits true continued child text/repeated headers through two shared views and drags child columns at three zoom scales using points inside the visible viewport. NativeEvents and timer settling bound synthetic input; physical multi-window/DPI stress remains open.

## Rotated navigation

The current installed profile uses SDK 0.20.3 / writer 0.1.16. The serial
`typelior-rotated-navigation` case runs 400 cycles across two real native windows,
both quarter-turn directions and four zoom values. It deliberately supplies stale
incoming text/composition state before complete non-text injection, verifies no
source edits and checks API-placement goal reset. This does not claim physical
keyboard/IME or per-monitor DPI coverage. Repeat with CTest --repeat until-fail:N;
actual campaigns and the earlier failure are recorded in host QUALITY.
