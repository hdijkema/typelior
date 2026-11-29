# Rich structure schema experiment

The standalone headless probe passes **1/1** against the installed writer core.
It uses actual immutable text/bookmark/field snapshots and a scratch candidate
story graph containing structural IDs/geometry only. It is not an application
sidecar or a second text model; no prototype API is exported to consumers.

The fixture partitions paragraph IDs into a body, two table-cell stories, one story
flowing through two text boxes, and a footnote. A floating image and text frames
reference real core bookmark anchors; a review-like range and PAGE field exercise
attachment and per-frame occurrence values. Text edits/undo use the actual core.

Validators reject duplicate paragraph ownership, wrong child roles, invalid table
dimensions, ownership cycles, disconnected/cyclic linked boxes and missing anchors.
The negative history test demonstrates that independently maintained app topology
becomes invalid when core text is undone: production topology MUST join the same
DocumentState/history transaction. That rejected design is an important result,
not a claim that the current editor already supports rich objects.

Accepted direction for the next stage: a canonical story/block graph with ordered
paragraph/table blocks, object-owned child stories, stable IDs and one snapshot/
undo authority. A paragraph registry can remain a storage detail; it cannot remain
the implicit body sequence for all stories. Bookmarks must not accidentally span
unrelated stories. Linked frames share one story rather than cloning its text.

Not implemented/qualified here: actual row/cell editing, spans, frame overflow,
wrap geometry, image decoding, note placement/numbering, headers/footers, IME,
rich field runs, layout or DOCX roundtrips. The graph is deliberately isolated
until integrated into the real core; do not bind it directly into Typelior's UI.

```powershell
cmake -S poc/structure -B build/structure -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:/devel/zc5/FLTK/fltk-writer/build/install-core;C:/devel/dependencies/utf8proc-2.12.0/install"
cmake --build build/structure --config Release
ctest --test-dir build/structure -C Release --output-on-failure
```

No display, Word, rendering dependency, filesystem data or network is required.
The [source design](main.cpp.design.md) explains the concrete checks and limits.
