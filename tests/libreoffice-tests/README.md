# LibreOffice compatibility documents and Word references

This is Typelior's local fixture location. Typelior owns engine/widget/application
compatibility qualification; fltk-writer remains the reusable editor component.
Word is the behavior and layout reference. See the [strict campaign and setup](../corpora/ooxmlimport/README.md)
and the single [roadmap](../../docs/ROADMAP.md).

| Directory | Contents |
| --- | --- |
| [documents](documents/) | 164 `lo-import-*.docx` input copies (pins recorded separately), three older export-directory DOCX fixtures and the LibreOffice MPL notice |
| [word-reference](word-reference/) | Four existing Word-exported PDFs, their four Word-resaved DOCX files and original capture receipts |
| [word-inputs](word-inputs/) | Four owned input copies, capture cases and alias-to-original mapping |

The source DOCX files were moved byte-for-byte from build/docx-corpus-cache.
The two Word directories were moved intact from their build locations. These
inputs now survive removal of ordinary build output. Generated pipeline results,
converted checkpoints and CTest logs still belong under build, not here.

## Existing PDF references

| Original in documents | PDF in word-reference |
| --- | --- |
| [lo-import-xml_space.docx](documents/lo-import-xml_space.docx) | [lo-space.pdf](word-reference/lo-space.pdf) |
| [lo-import-tdf141969-font_in_table_with_style.docx](documents/lo-import-tdf141969-font_in_table_with_style.docx) | [lo-table-font.pdf](word-reference/lo-table-font.pdf) |
| [lo-import-numbering-circle.docx](documents/lo-import-numbering-circle.docx) | [lo-numbering.pdf](word-reference/lo-numbering.pdf) |
| [lo-import-table_width.docx](documents/lo-import-table_width.docx) | [lo-table-width.pdf](word-reference/lo-table-width.pdf) |

The four original capture PDFs above have embedded fonts. Additional user-supplied
Word/ClawPDF references can be placed directly beside their original DOCX in
documents with the same basename. The first such local campaign includes twelve
pairs (thirteen reference pages); all their used fonts were embedded. Current
file counts grow as references are added and should be discovered from the directory.
Additional manually exported/printed PDFs can go in word-reference using their
original DOCX basename so they can be paired directly. Keep the existing capture
files unchanged: their hashes bind the recorded observations.

## Test adjacent DOCX/PDF pairs

From the Typelior root, supply the existing built test binaries and a fresh output:

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe tests/docx/private_corpus.py --inputs tests/libreoffice-tests/documents --output build/lo-pdf-pairs-next --io build/docx-io/Release/typelior-docx-io.exe --renderer build/Release/table-spans/typelior-docx-render.exe --paired-only --native build/Release/table-spans/typelior-document-input.exe
```

This selects adjacent pairs only, snapshots source bytes and tests strict import,
repeated semantic save/reopen, unchanged recovery/line geometry, isolated edits,
Undo/Redo and optional serial native two-view input. Unsupported inputs are real
failing targets in paired mode. No Word, printer, normal preferences or source
mutation is involved. PDF page counts are a separate observation, not a layout
pass; inspect rendered PDFs and record actual font resources as well.

The local pair campaign deliberately tests the files currently supplied by the
user. It does not silently substitute pristine upstream bytes. A file changed in
Word will differ from its pinned inventory and the separate strict pinned corpus
will correctly reject that byte mismatch until it is reconciled explicitly.

## Storage and reproduction

The local .gitignore excludes the binary fixture/capture directories. Tracked
source inventories remain in tests/corpora/manifest.json and
tests/corpora/ooxmlimport/manifest.json; they pin sizes, SHA256, source revision,
notice and upstream test references. Only the explicit fetch command downloads.
Tests and ordinary builds stay offline and reject missing/changed inputs.
After a fresh clone, use the setup commands linked above. The three older
export fixtures use the separate tests/corpora/README.md setup, with this same
documents directory. Their diagnostic contracts do not certify Word compatibility.
