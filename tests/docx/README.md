# Executable DOCX interchange qualification

These are real C++ engine import/export tests, separate from the earlier fixture
ZIP/XML checks in `../corpora`. All documents are synthetic or explicitly pinned
external fixtures. The application UI, user recovery store and clipboard are
never accessed. Normal tests require no network, Word, fonts, renderer or display.

Installed SDK consumer, PowerShell:

```powershell
cmake -S tests/docx -B build/docx-io `
  -DCMAKE_PREFIX_PATH="C:/devel/zc5/FLTK/turjan-docengine/build/install-docx;C:/devel/dependencies/utf8proc-2.12.0/install" `
  -DPython3_EXECUTABLE=C:/devel/dependencies/build-tools/Scripts/python.exe
cmake --build build/docx-io --config Release
ctest --test-dir build/docx-io -C Release --output-on-failure
```

For source qualification, configure a separate `build/docx-source` with
`-DTYPELIOR_DOCX_ENGINE_SOURCE=C:/devel/zc5/FLTK/turjan-docengine` and only the utf8proc
prefix. To enable the three cached upstream conversions, additionally supply
`-DTYPELIOR_DOCX_CORPUS_DIR=C:/devel/zc5/FLTK/typelior/build/docx-corpus-cache`.
First fetch through the existing explicit corpus workflow; CMake/tests never fetch.

`contracts.cpp` compares effective character properties, paragraph flow, source
story order, owner spans, table/row/cell properties and visible border segments.
It also tests source immutability, deterministic bytes, bookmarks/styles and
unsupported export/cancellation, and opening into a live document (`replace_document`
with `first_id`, Undo/Redo, rejection of colliding identities). `packages.py` creates independent ZIP/XML inputs,
checks C++ output through Python implementations and exercises rejected packages, the
information-level normalizations (theme colors, autofit tables) and character-style
flattening including a cyclic chain.
`corpora.py` verifies pinned bytes before using C++ and distinguishes expected
strict limitations from explicit partial conversion. Those negative contracts
are not compatibility passes for the original documents.
`mutations.py` applies 400 deterministic damaged-XML mutations (changed or
overflowing numbers, removed/duplicated nodes, flipped bytes, truncation, swapped
values and deep nesting) to generated and optional pinned packages. Each import,
and for odd cases the lossy export of the accepted model, must succeed or fail with
a structured error/report; a crash or 20-second hang fails. It is a regression
guard, not coverage-guided fuzzing or a security proof.

## Explicit Word reference run

Close user Word yourself before this optional command. The existing capture
runner refuses an existing Word process; it never attaches to user documents.
Use a fresh output folder, two generated inputs and a cases JSON file containing
`[{"id":"docx-flow"},{"id":"docx-tables"}]`:

```powershell
python tests/reference/run-word-capture.py build/docx-io/generated `
  build/docx-io/word-capture --timeout 55 --cases build/docx-io/word-cases.json
python tests/docx/verify-word.py build/docx-io/Release/typelior-docx-io.exe `
  build/docx-io/generated build/docx-io/word-capture
```

The capture opens synthetic files read-only, writes new Word DOCX/PDF copies,
preserves input hashes and records Word/platform versions. Offline verification
checks hashes and strict C++ reimport. The capture uses normal Word open/save;
it is not independent XSD validation or a guarantee that Word never internally
normalized a package. Pixel/pagination fidelity is a separate gate.

The executable also supports `inspect INPUT [OUTPUT] [lossy]` as a small technical
proof of concept. Its file writes are for explicitly named test outputs; this
is not Typelior's save workflow. The application's Open/Save As DOCX (coverage dialog,
atomic destination handling) is src/docx_files.cpp and src/docx_actions.cpp, tested by
`typelior-docx-workflow-model` and the native smoke.


SDK 0.20.2 adds regressions for narrow/equal/nested saved grids and six theme-color
locations with real RGB, automatic/missing fallback and malformed values. The
native host additionally registers typelior-docx-native (`typelior --docx-smoke`
in native-test builds): it uses the same smoke-only isolated state and qualifies
filename/Save-As behavior on replacement Undo/Redo without depending on unrelated
interaction stages. Normal startup does not enter this path.

SDK 0.20.3 exports explicit compatibility mode 15 and qualifies legacy-percentage strict/partial reports. The legacy tablePreferredWidth corpus case requires explicit opt-in again; autofit remains information, but that does not make old percentage measurement equivalent.
