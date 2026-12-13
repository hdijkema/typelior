# LibreOffice OOXML import cases, qualified against Word

Word is the behavior reference. LibreOffice supplies public regression inputs
and source assertions to investigate, not our functional ceiling. A Word-readable
DOCX or DOCM that Typelior cannot process remains an open compatibility target.
Rejection, an unsupported diagnostic, a crash or a timeout is a failing campaign
case. There is no expected-unsupported whitelist, lossy fallback or WILL_FAIL.
Inputs whose Word behavior is not yet observed stay Word-unverified; an importer
error alone cannot establish that an input is invalid.

Local documents/PDFs are grouped under [tests/libreoffice-tests](../../libreoffice-tests/README.md).

## Inventory and explicit offline setup

[manifest.json](manifest.json) admits all **164 DOCX** files directly under
`sw/qa/extras/ooxmlimport/data` at LibreOffice commit
`f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44` (3,406,610 bytes).
The directory's PNG is not a DOCX target. Each case records SHA256, size, pinned
URL and test name/source line from the two inspected C++ regression files.
This is the import directory, not every OOXML file under all of `sw/qa`.
The existing three export-directory diagnostic fixtures remain separate.

From the Typelior repository, using the existing built standalone DOCX consumer:

```powershell
python tests/corpora/fetch.py tests/corpora/ooxmlimport/manifest.json tests/libreoffice-tests/documents
cmake -S tests/corpora/ooxmlimport -B build/libreoffice-import-tests -DPython3_EXECUTABLE=C:/devel/dependencies/build-tools/Scripts/python.exe -DTYPELIOR_DOCX_CORPUS_DIR=C:/devel/zc5/FLTK/typelior/tests/libreoffice-tests/documents -DTYPELIOR_DOCX_IO_EXECUTABLE=C:/devel/zc5/FLTK/typelior/build/docx-io/Release/typelior-docx-io.exe
ctest --test-dir build/libreoffice-import-tests -C Release --output-on-failure
```

Only the explicit fetch accesses the network. Builds/tests never download.
Missing, changed or escaped cached inputs fail. Binaries and the pinned MPL
notice stay in the ignored cache; this inventory does not approve their public
redistribution. The campaign currently contains real failing compatibility targets;
do not count them as passing contract tests or disable them to obtain a green score.

## What is measured

`campaign.py MANIFEST CACHE CONSUMER OUTPUT [--case ID]` invokes strict import,
export, original-versus-saved model comparison, reimport/export, then a second
model comparison. It retains bounded subprocess output and per-case reports in
OUTPUT. Only its two known derived DOCX outputs are replaced. Originals are
checked before and after each case. Every failed stage makes the campaign exit 1.
A separate CMake suite exposes each target individually; the ordinary host suite
only runs the synthetic harness guard test, without requiring public downloads.

A pipeline pass establishes the implemented comparator's body/table/effective
formatting contract. It does **not** certify all OOXML parts, Word pagination,
visual fidelity, editing or macro behavior. Full Word compatibility is explicitly
unqualified for every current target, including pipeline passes. Results and
priorities live in the single [roadmap](../../../docs/ROADMAP.md) and
[QUALITY](../../../docs/QUALITY.md), not an expected-failure baseline.

## Word observations and regeneration

`word-observations.json` records four actual Word 16.0 build 16.0.20625 read-only
opens, saves and PDF exports. It contains hashes/counts, no document prose. The
owned capture harness disabled macros and never attached to a user's Word session.
Two inputs now match Word's logical main-story text; numbering/table-width cases
still expose import gaps. A Word open alone is not full semantic/layout parity.

Use the existing `tests/reference/run-word-capture.py` protocol with fresh owned
input/output directories and safe aliases; do not automate an existing user Word.
An explicit JSON mapping binds alias to `upstream_filename`:

```json
{"lo-space":"xml_space.docx","lo-table-font":"tdf141969-font_in_table_with_style.docx","lo-numbering":"numbering-circle.docx","lo-table-width":"table_width.docx"}
```

For a completed capture, regenerate metadata without starting Word:

```powershell
python tests/corpora/ooxmlimport/record_word.py tests/corpora/ooxmlimport/manifest.json tests/libreoffice-tests/word-reference tests/libreoffice-tests/word-inputs/mapping.json build/word-observations-new.json
```

Review before replacing the tracked observations. The recorder verifies input
identity and captured DOCX/PDF hashes. Logical paragraphs are extracted from
Word-resaved XML, including nested tables. COM's paragraph enumeration includes
virtual end-of-row entries: one captured table had four COM entries but three
actual XML paragraphs. Those virtual entries are not invented source paragraphs.
Literal tabs/breaks in text and explicit w:tab/w:br are distinguished by Word's
own saved XML. Keep significant whitespace; do not normalize differences away.

The first Word-confirmed fixes are OPC main-part Default/Override resolution and
w:t xml:space interpretation. A matching text digest still says nothing about
fonts/paragraph metrics, drawings, notes or Word editing parity.
