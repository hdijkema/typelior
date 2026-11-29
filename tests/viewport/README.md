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

Recorded [results](results.json) identify the actual platform and qualified scope.
