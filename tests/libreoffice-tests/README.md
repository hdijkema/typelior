# LibreOffice compatibility documents and Word references

This is Typelior's local fixture location. Typelior owns engine/widget/application
compatibility qualification; fltk-writer remains the reusable editor component.
Word is the behavior and layout reference. See the [strict campaign and setup](../corpora/ooxmlimport/README.md)
and the single [roadmap](../../docs/ROADMAP.md).

| Directory | Contents |
| --- | --- |
| [documents](documents/) | 164 pinned `lo-import-*.docx` originals, three older export-directory DOCX fixtures and the LibreOffice MPL notice |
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

All referenced PDF fonts were checked as embedded. These four are actual Word
exports; the other 160 import fixtures do not yet have Word PDF references.
Additional manually exported/printed PDFs can go in word-reference using their
original DOCX basename so they can be paired directly. Keep the existing capture
files unchanged: their hashes bind the recorded observations.

## Storage and reproduction

The local .gitignore excludes the binary fixture/capture directories. Tracked
source inventories remain in tests/corpora/manifest.json and
tests/corpora/ooxmlimport/manifest.json; they pin sizes, SHA256, source revision,
notice and upstream test references. Only the explicit fetch command downloads.
Tests and ordinary builds stay offline and reject missing/changed inputs.
After a fresh clone, use the setup commands linked above. The three older
export fixtures use the separate tests/corpora/README.md setup, with this same
documents directory. Their diagnostic contracts do not certify Word compatibility.
