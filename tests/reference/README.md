# Word reference protocol and completed first capture

Six synthetic inputs were captured with Word **16.0, build 16.0.20625** on Windows,
2026-11-28. Word saved six separate DOCX copies and exported seven PDF pages. The
independent verifier checks exact authored text/tabs/soft breaks in the resaved
XML, PDF page counts and physical dimensions; all pass. All seven content previews
were inspected. This is Word self-roundtrip/reference evidence. At the time of this capture
our production DOCX importer, paginator and writer-to-Word roundtrip did not exist; the
DOCX component exists now (see tests/docx and [DOCX chapter](../../docs/ROADMAP.md#docx-docx-support-plan)), a paginator comparison
for arbitrary documents does not.

The reviewed metadata baseline is
[word-16.0.20625-observed.json](baselines/word-16.0.20625-observed.json). Original
PDF/DOCX artifacts and font/bounding-box reports are generated under
build/word-final-reference (latest bounded PowerShell-launcher capture). Earlier
working captures remain in build/word-py-references and build/word-bounded-reference-v3.
The baseline records actual source/output hashes, observations and capture status.
It contains synthetic content only.

## Reproducible input profile

cases.json supplies authored inputs, expectations and rationale. The generator
uses explicit Word compatibility mode 15, Dutch language, a default tab of 720
twips (36 points), page size 11906 x 16838 twips and Liberation Serif requests.
Custom tabs are separate from the periodic default. Stable ZIP timestamps permit
identical regeneration on the tested Python 3.10/zlib environment; other toolchain
versions have not been qualified for byte-identical ZIP hashes.

```powershell
py -3.10 tests/reference/generate.py build/reference-inputs
py -3.10 tests/reference/verify-baseline.py build/reference-check
```

The second command is **offline** and uses only the standard library. It verifies
input hashes and reviewed text/format/page observations without starting Word.
Set TYPELIOR_REFERENCE_PYTHON to the Python executable to include this optional
check in CTest. Changing fixture bytes requires recapture/review.

## Optional local capture

Close existing Word sessions first. The tool refuses to attach to them. Supply
a Python installation with pywin32 (tested 312); it is optional reference equipment,
never an application build/runtime dependency. From Typelior's root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/reference/capture-word.ps1 `
  -PythonExecutable C:/devel/dependencies/build-tools/Scripts/python.exe `
  -InputDirectory build/reference-inputs -OutputDirectory build/word-next-reference
```

The PowerShell script is a thin launcher for run-word-capture.py and capture-word.py.
The parent bounds the campaign to 55 seconds by default and retains stdout/stderr.
The worker uses pywin32 COM marshalling, creates its own Word instance, disables
document macros there, opens only the named synthetic inputs read-only without
recent-file entries, and saves/exports to a **fresh** output folder. Source hashes
must remain unchanged. The active printer is recorded but nothing is printed.
No Word security, add-in, Normal.dotm or system execution-policy settings change.
ExecutionPolicy above applies only to the child PowerShell process.

Close/Quit run in finally. For a stalled worker, the parent stops only the Word
process whose PID, creation timestamp and executable path match the worker's
recorded identity. Missing/mismatched identity never authorizes termination.
Identity becomes available after the first synthetic document opens; a startup
stall before that point cannot safely be cleaned up by this guard. Partial
campaigns are unapproved; retain logs and choose a new folder for retry.

The disposable-child guard test needs pywin32 but no Word:

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe tests/reference/verify-runner.py build/reference-runner-safety
```

## Independent output review

With pypdf, Pillow and Poppler tools available, run:

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe tests/reference/verify-capture.py build/word-next-reference
```

It verifies hashes, Word-resaved XML, PDF counts/dimensions, writes PDF font reports
and text bounding boxes, renders all pages and makes a contact sheet. Inspect full
pages as well when content extends beyond the sheet's top-page crops. Capture
success alone never proves layout equivalence.

Actual Unicode-case PDF fonts include Liberation Serif, MS Mincho, Segoe UI Emoji
and Aptos. Some fallbacks are installation-specific; they are not bundled writer
dependencies. Word renders the flag sequence as **NL** in this captured profile
while retaining original scalars in DOCX. Do not adopt that display as a desired
engine result without an explicit fixture decision. Requested font names do not
identify actual fallback bytes. Cross-renderer geometry remains incomparable until
all relevant font files, versions and layout settings are pinned.

## Comparison levels and remaining work

1. Package: ZIP integrity and XML parsing.
2. Semantics: authored text, styles, breaks, objects, reviews and preservation.
3. Geometry: lines, baselines, page breaks and object rectangles in physical units.
4. Raster: fixed-scale images with explicit antialiasing tolerances.
5. Editing: recorded operations, attachment, undo and saved review behavior.
6. Roundtrip: Word -> writer -> Word and writer -> Word -> writer, with declared
   supported profiles and loss reports.

Current evidence covers input packaging, Word observations/self-roundtrip and PDF
page output. The headless Cairo probe qualifies a separate basic backend path; it
does not compare writer pagination against these Word files. Geometry/operation
comparison follows the actual layout/import implementation. Keep compatibility and
book typography profiles distinct and document deliberate differences.

## Earlier investigation and macro suggestion

The initial PowerShell COM path stalled or hit PSObject/by-reference conversion
errors. pywin32 successfully completes SaveAs2/ExportAsFixedFormat; that is a proven
working route, not a full diagnosis of every earlier timeout. A synthetic VBA module
and optional import probe were prepared, but no usable VBProject was exposed by
that binding, so the macro was **not executed**. Security policy was not weakened.
There is no need for a startup macro to run the now-working reference campaign.

Structural table/float/note/text-box research has separately passed; see
[the structure probe](../../poc/structure/README.md) and
[phase 2 results](../../docs/ROADMAP.md#stage2-phase-2-results-and-phase-3-entry-gate). Its graph is research evidence,
not a writable application model or completed rich-document editor.

## Paragraph pagination reference (2026-12-03)

A separate seven-case campaign with Word 16.0 build 16.0.20625 now matches
Turjan's per-page text across fifteen pages: widow/orphan, keep-lines, keep
chains, explicit breaks, oversized paragraphs and oversized chains. Actual Word
controls, exact 15pt line spacing, requested 11pt Liberation Serif, physical page
boxes and Word-resaved text were verified. The fifteen paired PDF pages were
rendered and inspected in build/word-pagination-reference/pagination-contact-sheet.png.

[Reviewed baseline](baselines/word-pagination-16.0.20625.json) records input and
PDF hashes/page text. The original six-case baseline is unchanged. The generator
accepts optional --cases without changing the original fixture bytes:

```powershell
py -3.10 tests/reference/generate.py build/pagination-reference-inputs --cases tests/reference/pagination-cases.json
C:/devel/dependencies/build-tools/Scripts/python.exe tests/reference/run-word-capture.py build/pagination-reference-inputs build/word-pagination-next --cases tests/reference/pagination-cases.json --timeout 55
C:/devel/dependencies/build-tools/Scripts/python.exe tests/reference/verify-pagination.py build/word-pagination-next build/layout/pagination
```

The same fresh-output and owned-process guard applies. No existing Word process
was attached to; no document was printed and no user document was opened. Word
closed normally after the complete campaign. The current engine PDFs come from
the typelior-pagination-layout fixture built against the installed SDK.

For normal regression checks, run the offline mode with pypdf and no Word:

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe tests/reference/verify-pagination.py build/pagination-offline-inputs build/layout/pagination --offline
```

The layout suite registers this check when TYPELIOR_LAYOUT_VERIFY_PYTHON is set.
It regenerates fixture hashes and compares current engine output against the
reviewed Word page text, rather than only checking a historical self-roundtrip.

This establishes the selected paragraph page-boundary behavior, not full Word
layout or production DOCX interoperability. Glyph geometry still differs: in the
first widow-case Line, Poppler reports Word yMin=17.187360pt versus engine
16.176783pt, and word widths 20.236320pt versus 20.157715pt. Word's PDF also
references Aptos as well as Liberation Serif; font requests do not pin every
actual font byte. These observations remain a future typography/font-resolution
comparison, not a reason to alter pagination geometry without evidence.

Microsoft's [KeepWithNext](https://learn.microsoft.com/en-us/office/vba/api/word.paragraphformat.keepwithnext),
[KeepTogether](https://learn.microsoft.com/en-us/office/vba/api/word.paragraphformat.keeptogether)
and [pagination controls](https://support.microsoft.com/en-us/word/line-and-page-breaks)
describe the public reference behavior. The actual captured output supplies the
runtime evidence for these cases.

## B.2 table operations

The optional cases generated by generate-table-topology.py exercise actual Word
Table.Split before row 3, assert the one empty separator and delete only that
separator to join the two tables. Inputs have horizontal merged cells and pinned
preferred widths; the existing isolated bounded runner opens only these synthetic
files and records Word version, hashes and operations. No user document is used.

Microsoft documents [Table.Split](https://learn.microsoft.com/en-us/office/vba/api/word.table.split)
as inserting an empty paragraph; [Range.Delete](https://learn.microsoft.com/en-us/office/vba/api/word.range.delete)
is used only on the verified gap. Runtime XML/PDF supplies the actual evidence.
The earlier vertical-span input returned Word COM error 0x80070057 (object deleted)
without creating a second table, even after repagination. Those failed captures
are not passed evidence. Engine vertical-span clean-boundary tests remain separate;
the recorded Word B.2 baseline deliberately covers the working horizontal case.

Observed Word normalization: after splitting, the upper two rows both contain
3000-twip merged cells. Word reduces their grid to [3000,3000], while the engine
keeps [1000,2000,3000] and explicit spans to preserve logical column identity.
Physical first-row widths match. Word's join restores its three-column grid.
The baseline records this distinction; it is not byte-identical DOCX parity.

## Continued-cell alignment observation (2026-12-06)

Four generated single-row/span center/bottom cases were captured by the existing
bounded runner in Word 16.0.20625. No existing Word process was attached. Source
inputs remained read-only; outputs are under build/word-cell-alignment-reference.
Independent pypdf observations and reviewed row/span bottom rasters show one short
marker on page zero, aligned inside that physical fragment. The reviewed metadata
is baselines/word-cell-alignment-16.0.20625.json; generate-cell-alignment.py reproduces
its source hashes. Layout verification uses this baseline offline, without Word.
This is alignment-policy evidence. Requested font names, minimum row-height mapping
and full pagination/row packing are separate compatibility work; do not infer exact
Word geometry or font-byte identity from these four captures.

## Nested-row qualification (2026-12-07)

Nested tall-row probes use generate-nested-rows.py, the existing bounded run-word-capture.py and observe-nested-rows.py. Capture only owned synthetic documents; reject existing Word sessions. The reviewed word-nested-rows-16.0.20625.json baseline is source-hashed and checked offline by verify-nested-rows.py. Native repeats inner headers; Word in these probes does not. This explicit policy difference is not DOCX/font/packing parity.

## External compatibility corpora (2026-12-07)

The [source-backed corpus review](../../docs/DOCX-COMPATIBILITY-CORPORA.md) inventories LibreOffice, neurotic_docx_bench, Open XML SDK/PowerTools and POI. Reuse qualified, pinned fixtures and feature assertions alongside owned Word captures; separate schema, semantics, visual output and editing. The external corpus has not been adopted or executed, and the production DOCX importer/exporter remains pending. Dataset licences do not automatically grant rights to every collected document.

## First integrated fixture stage (2026-12-07)

Three LibreOffice table fixtures are now cached explicitly and registered as optional offline CTest package/property checks, with one corruption/path/expectation contract. See tests/corpora/README.md (relative to the repository root) for setup and notice boundaries. Source and installed host profiles run these four checks. This advances fixture qualification only: engine DOCX import/export, roundtrip and Word rendering remain unimplemented/unqualified. No external binaries were vendored into the repository.

## Resolved rotated peer-frame reference (2026-12-08)

The layout profile produces seven native PDF/production-DOCX probes under
build/layout/rotated-row-frames: short/long/soft-break/multiple paragraphs, both
quarter turns, nested ownership and a narrow cell with a tall horizontal peer.
Actual Word 16.0.20625 exports retain identical rotated text column breaks. The
source-hashed word-rotated-frames-16.0.20625.json baseline also retains measured
font/origin differences; this is not exact row-border or standalone auto-height
parity. The paired PDFs were rendered for visual review.

The offline CTest verifier is fixture-ordered after the producer and never starts
Word. To create a new live observation, first finish fixture generation and copy
its DOCX inputs and cases.json to an immutable separate build directory. Then run
the existing bounded run-word-capture.py with --cases. Do not regenerate those
inputs while Word has them open. verify-rotated-frames.py --capture creates new
baseline metadata exclusively after source/PDF hashes and all column text agree;
review the rendered pairs and recorded differences before committing metadata.

An earlier overlapping generator/live capture failed on a Word-locked synthetic
input and then timed out. No user Word session or user input was involved. The
final campaign used finished immutable copies and closed normally. Broad normal
CI remains Word-free. Exploratory all-rotated rows reveal a separate Word policy
that can keep rows short and allow excessive cross-axis columns; native auto-height
optimization/overflow policy remains an explicit open gate.

The earlier external-corpus notes above describe their research-stage date. The
current implemented interchange scope is maintained in the engine's
[DOCX profile](../../../../turjan-docengine/docs/DOCX-PROFILE.md), with delivery
and remaining compatibility gates in the single Typelior roadmap.
