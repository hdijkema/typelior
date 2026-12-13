# DOCX compatibility reference corpora

Research inventory date: 2026-12-07. The research below describes inspected sources.
The implemented reader/writer now supports the declared initial profile; see
QUALITY.md for actual synthetic, public-pinned and explicit local campaign results.
Neither inventory counts nor a successful native layout imply general DOCX fidelity.

## Current integration (2026-12-13)

All 164 direct import-directory DOCX files are now pinned targets in
[tests/corpora/ooxmlimport](../tests/corpora/ooxmlimport/README.md). Their two C++
regression sources were inspected and linked per case. Word is the authority,
not LibreOffice's functional limits: rejects stay failing/open compatibility
cases; Word-unverified inputs remain unverified. Four actual Word captures add
acceptance and logical main-story text evidence. Current counts and limitations
belong in QUALITY and the single ROADMAP. This updates the initial small-selection
recommendation below; the rest of sw/qa is not yet fully integrated.

## Original research recommendation

Reuse a small, pinned selection of existing regression documents and their
feature-level expectations, alongside our owned synthetic Word captures. Start
with 30 classified documents rather than importing a whole repository. Evaluate
neurotic_docx_bench as separate reference equipment, especially its paired Word
PDFs and scoring methodology. Do not copy its whole web-collected corpus or its
benchmark implementation into the LGPL-oriented engine/widget repositories.

There is useful existing test material, but the inspected projects do not provide
one interchangeable certification that proves XML correctness, full semantic
roundtrip, exact Word pagination and interactive editing together. Keep those
measurements separate and report unsupported features explicitly.

The [ECMA-376 specification](https://ecma-international.org/publications-and-standards/standards/ecma-376/) separately defines vocabularies, packaging and producer/consumer requirements. It is the normative format reference; the inspected regression corpora and Word PDFs supply additional implementation evidence.

## Sources actually inspected

| Source | Useful material | Observed scope | Initial disposition |
| --- | --- | --- | --- |
| LibreOffice Writer | Import/export regressions, narrow bug reproductions, model/XML/layout assertions | 1,379 direct DOCX entries in `sw/qa/extras/ooxmlexport/data`; 164 in `ooxmlimport/data`, counted from nontruncated Git trees | Primary candidate for feature-focused cases; select files and trace corresponding assertions/provenance |
| neurotic_docx_bench | Paired DOCX/Word PDFs, compare/revision material, hashes and independent page metrics | Corpus README describes 2,925 document/PDF pairs and a 1,000-document conversion edition; these totals are upstream descriptions, not an independently downloaded corpus count | Evaluate separately; rights/source qualification precedes fixture adoption |
| Open XML SDK | Package/schema/relationship validation, Strict/Transitional and intentionally malformed inputs | `DocxTests01.cs` validates Office 2013 content controls, relationship types, strict documents and unknown elements; resources are embedded test assets | Candidate optional development-time validator, not a renderer or application dependency |
| Open XML PowerTools | Formatting, numbering, fields, nested content and review/comparison cases | 244 direct DOCX entries in `TestFiles`, plus nested directories; C# tests reference deleted/inserted rows, fields, numbering and paragraphs | Strong complementary semantic/review corpus |
| Apache POI XWPF | Document/table structure and read/write regressions from another implementation | 130 direct DOCX entries in `test-data/document`; Java table tests assert width modes, rows/cells and text | Complementary parser/semantic robustness cases, not a Word visual oracle |

Counts are directory entries at the pins below, not unique-document totals across
projects. Other formats, nested subdirectories and duplicates are not silently
included. A test filename alone does not establish its expected behavior.

### Pins and primary source paths


**LibreOffice/core**, commit `f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44`.

- [sw/qa/extras/ooxmlexport](https://github.com/LibreOffice/core/tree/f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44/sw/qa/extras/ooxmlexport)
- [sw/qa/extras/ooxmlimport](https://github.com/LibreOffice/core/tree/f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44/sw/qa/extras/ooxmlimport)
- [sw/qa/extras/ooxmlexport/ooxmlexport27.cxx](https://github.com/LibreOffice/core/blob/f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44/sw/qa/extras/ooxmlexport/ooxmlexport27.cxx)
- [sw/qa/extras/ooxmlexport/ooxmlexport9.cxx](https://github.com/LibreOffice/core/blob/f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44/sw/qa/extras/ooxmlexport/ooxmlexport9.cxx)

**jandira-tech/neurotic_docx_bench**, commit `c68704cee03558c7d5da37354b025a63b375a131`.

- [corpus/README.md](https://github.com/jandira-tech/neurotic_docx_bench/blob/c68704cee03558c7d5da37354b025a63b375a131/corpus/README.md)
- [corpus/NOTICE](https://github.com/jandira-tech/neurotic_docx_bench/blob/c68704cee03558c7d5da37354b025a63b375a131/corpus/NOTICE)
- [pyproject.toml](https://github.com/jandira-tech/neurotic_docx_bench/blob/c68704cee03558c7d5da37354b025a63b375a131/pyproject.toml)
- [src/neurotic_docx_bench/docx_to_pdf.py](https://github.com/jandira-tech/neurotic_docx_bench/blob/c68704cee03558c7d5da37354b025a63b375a131/src/neurotic_docx_bench/docx_to_pdf.py)
- [src/neurotic_docx_bench/page_metrics.py](https://github.com/jandira-tech/neurotic_docx_bench/blob/c68704cee03558c7d5da37354b025a63b375a131/src/neurotic_docx_bench/page_metrics.py)
- [tests/test_page_metrics.py](https://github.com/jandira-tech/neurotic_docx_bench/blob/c68704cee03558c7d5da37354b025a63b375a131/tests/test_page_metrics.py)

**dotnet/Open-XML-SDK**, commit `431ab05cf160248cc3885a4a766026d4f8243792`.

- [test/DocumentFormat.OpenXml.Tests/DocxTests01.cs](https://github.com/dotnet/Open-XML-SDK/blob/431ab05cf160248cc3885a4a766026d4f8243792/test/DocumentFormat.OpenXml.Tests/DocxTests01.cs)
- [test/DocumentFormat.OpenXml.Tests.Assets/TestAssets.cs](https://github.com/dotnet/Open-XML-SDK/blob/431ab05cf160248cc3885a4a766026d4f8243792/test/DocumentFormat.OpenXml.Tests.Assets/TestAssets.cs)
- [LICENSE](https://github.com/dotnet/Open-XML-SDK/blob/431ab05cf160248cc3885a4a766026d4f8243792/LICENSE)

**OpenXmlDev/Open-Xml-PowerTools**, commit `536ca1fb4bcdce1f4c920658bd66807b970393d7`.

- [OpenXmlPowerTools.Tests/FormattingAssemblerTests.cs](https://github.com/OpenXmlDev/Open-Xml-PowerTools/blob/536ca1fb4bcdce1f4c920658bd66807b970393d7/OpenXmlPowerTools.Tests/FormattingAssemblerTests.cs)
- [OpenXmlPowerTools.Tests/WmlComparerTests.cs](https://github.com/OpenXmlDev/Open-Xml-PowerTools/blob/536ca1fb4bcdce1f4c920658bd66807b970393d7/OpenXmlPowerTools.Tests/WmlComparerTests.cs)
- [TestFiles](https://github.com/OpenXmlDev/Open-Xml-PowerTools/tree/536ca1fb4bcdce1f4c920658bd66807b970393d7/TestFiles)
- [LICENSE](https://github.com/OpenXmlDev/Open-Xml-PowerTools/blob/536ca1fb4bcdce1f4c920658bd66807b970393d7/LICENSE)

**apache/poi**, commit `2e87c6f045a251a5687016b3d1726ff55996195b`.

- [test-data/document](https://github.com/apache/poi/tree/2e87c6f045a251a5687016b3d1726ff55996195b/test-data/document)
- [poi-ooxml/src/test/java/org/apache/poi/xwpf/usermodel/TestXWPFTable.java](https://github.com/apache/poi/blob/2e87c6f045a251a5687016b3d1726ff55996195b/poi-ooxml/src/test/java/org/apache/poi/xwpf/usermodel/TestXWPFTable.java)
- [legal/LICENSE](https://github.com/apache/poi/blob/2e87c6f045a251a5687016b3d1726ff55996195b/legal/LICENSE)

## Source findings that affect adoption

LibreOffice cases use C++ model, XPath and layout assertions rather than a universal
set of Word PDF screenshots. For example, ooxmlexport9 checks paragraph spacing
in body and table cells; ooxmlexport27 checks tab stops, column breaks in tables
and shape/header behavior. Preserve the rationale and distinguish LibreOffice
implementation expectations from an independently checked Word requirement.
Relevant table candidates include `table-auto-nested.docx`,
`table-row-data-displayed-twice.docx`, `table-cell-margin.docx`,
`tablePreferredWidth.docx`, `table-btlr-center.docx` and
`table-theme-preservation.docx`. Their presence was verified; they have not been
adopted, opened in Word or run through Typelior.

PowerTools FormattingAssemblerTests includes explicit revision cases for deleted
and inserted table rows, field codes, numbering and paragraph properties.
WmlComparerTests also uses before/after document pairs and OpenXmlValidator. Its
expected operations are more useful than treating successful ZIP/XML parsing as
compatibility. POI's XWPF table tests provide independent structural expectations
but do not establish paginated visual identity.

Open XML SDK validation is valuable as an external development tool. It cannot
prove that a file looks correct in Word, and diagnostic-contract tests must remain separate from compatibility scoring.
A Word-accepted input cannot be declared invalid solely because our parser or an
external validator rejects it; investigate actual Word behavior.
No .NET library is proposed as an engine/widget runtime dependency.

The inspected neurotic benchmark code reads pinned PDF tracks and scores actual
candidate outputs. Its page_metrics module describes ink Jaccard, local SSIM and
text/line-boundary comparisons; tests freeze upstream parity observations. Read
those definitions carefully: the text-boundary metric can skip pages with very
different line counts, so it must not replace source-conservation checks or a
truthful complete-document failure count. Its metrics have upstream provenance;
no blanket permission to copy individual modules is assumed from that alone.

At the inspected pin the full benchmark is AGPL-3.0-only and requires Python
>=3.14 with a substantial optional testing ecosystem. Our existing test Python
3.10 environment cannot simply install that current package. Prefer an isolated,
optional evaluation or a small adapter to our current runner over bringing its
whole dependency stack into application configuration/build/runtime.

The corpus README identifies Word-for-Mac PDF exports. Our owned captures use
Word for Windows. Platform, Word build, font files, compatibility mode, page
geometry and raster settings must be recorded before interpreting differences.
Do not treat matching font-family names as matching font bytes or require exact
screen antialiasing identity.

## Licence and provenance disposition

Repository software licences and document rights are separate inventory fields.
The inspected LibreOffice C++ source headers use MPL-2.0; its repository contains
additional licence texts and historical notices. Open XML SDK and PowerTools root
licences are MIT; POI's is Apache-2.0. These observations do not automatically
resolve every contributed binary document's provenance. Retain the applicable
notices and qualify each selected fixture before redistribution.

The neurotic corpus NOTICE is explicit: ODC-By 1.0 covers the collection, selection
and arrangement, not the copyright of individual documents collected from the
public web. Therefore a corpus-level attribution label is insufficient evidence
to vendor every DOCX/PDF into our public repositories. Select documented reusable
or owned synthetic cases first. Keep optional benchmark software separate from
the engine; this research does not change any project licence or import code.

## Integration plan

1. Define an initial DOCX capability profile and a 30-document smoke manifest:
   text/styles, tables including nested/spanning rows, selected images/fields,
   plus preservation/revision and malformed-package cases. Keep unsupported
   features explicit; the first profile is smaller than the full ambition.
2. For each admitted file record origin, immutable revision, SHA256, applicable
   licence/notice, expected schema status, tested feature, expected semantic
   values and reference platform/fonts. Download explicitly to an isolated cache;
   normal CMake configuration must not fetch corpora. Do not commit unrelated
   large repositories or unqualified public-web documents.
3. Run import, export and reimport tests. Compare source text/objects/references,
   style inheritance, table coverage/widths, relationships and supported review
   semantics. Declare unsupported or opaque-preserved parts rather than dropping
   them silently. Word must open exported files without repair for that profile.
4. Add optional schema/relationship validation and bounded owned Word capture.
   Compare page counts, physical rectangles, source text and fixed-scale raster
   output separately. Existing synthetic Word and native geometry tests remain
   useful and keep their current safety/ownership boundary.
5. Expand to a larger stratified corpus only after the smoke profile is useful.
   Record pass/fail/unsupported/preserved status and a per-feature report; a
   successful import of one simple document is not a full-compatibility score.

Typelior owns this equipment and manifests. Turjan++ owns document import/export
semantics and layout; fltk-writer consumes geometry and edit operations. No new
GUI widget, engine rewrite, copied benchmark framework or mandatory cloud service
is introduced by this decision. See shared writer ADR 091 for the Make or Reuse
Open Source boundary.

## Work performed and limits

Inspected five pinned repository inventories, actual C++/C#/Java/Python test or
scoring sources and relevant licence/NOTICE files. Read-only research artifacts
are in `build/docx-corpus-research` (ignored). No external document binaries were
vendored, no upstream scripts were executed, no Word session was started and no
application/engine code changed. Corpus execution and a compatibility score remain
pending the production importer/exporter and admitted fixture manifest.

## First integrated fixture stage (2026-12-07)

Three LibreOffice table fixtures are now cached explicitly and registered as optional offline CTest package/property checks, with one corruption/path/expectation contract. See tests/corpora/README.md (relative to the repository root) for setup and notice boundaries. Source and installed host profiles run these four checks. This advances fixture qualification only: engine DOCX import/export, roundtrip and Word rendering remain unimplemented/unqualified. No external binaries were vendored into the repository.

## Explicit supplied DOCX/PDF pairs

private_corpus.py captures user-supplied local inputs to a fresh ignored build
folder. Strict import, two semantic save/reopen comparisons, recovery roundtrip
and retained native line geometry are separate gates. Adjacent Word PDFs supply
independent page-count/visual evidence; equal page counts alone do not prove
equality. Informational theme/proofing normalization counts may disappear after
export and are not compared as layout. Unsupported cases remain visible in the
local report and are not counted as passed compatibility cases.

The private inputs and reports are not redistributed. Discovered defects are
reduced to owned synthetic tests. Current priority and remaining unsupported
features belong exclusively in ROADMAP.md's D2/current-execution sections.
