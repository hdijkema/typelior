# Word parity and improvement: qualification targets

## First reusable editor extraction (2026-12-13)

Writer 0.24.1 (commit 21cef7c, pushed) exports fltk-writer::formatting: paragraph target/common-value queries,
canonical patch/preset/indent commands and point conversion. Typelior retains a
small font-catalog adapter and using declarations for its old names; model tests
and the actual application link the public target. Token comparison confirms the
moved command implementation is unchanged apart from namespace/includes, removing
the host font adapter and corrected comments. No engine/schema/IO behavior changed.

Fresh writer Release build/install and rebuilt installed-SDK Typelior/model targets
succeed against engine 0.42.1. **15/15 selected regressions pass**:

- Writer source-build contracts 3/3 (1.53 s), including the new formatting consumer.
- Fresh independently installed formatting consumer 1/1 (0.29 s): only writer/engine/core Unicode prefixes; FLTK discovery disabled and imported GUI/layout/render targets explicitly rejected.
- Existing paragraph-formatting, named-styles, line-spacing and pagination workflows 4/4 (0.93 s).
- Actual-host smoke, styles pane at 100/125/150/200%, system-font resources and font UI 7/7 (58.72 s).

The second host tests mixed/common properties, independent editor selection,
atomic Undo/Redo, rollback on an invalid later target, no-op publication, named
preset identity and invariant point parsing. The initial test expected the wrong
exception class for an unknown ID; it now verifies the engine's actual out_of_range
contract. No production behavior was changed to satisfy that test.

Native tests ran serially after compilers completed, using isolated synthetic state
and owned FLTK windows; no user documents/preferences/Word/printer/system input.
Source-only sibling-engine headless configuration also succeeds; that additional
configuration is not claimed as a new engine-source rebuild. Logs:
writer build/editor-formatting-{writer,consumer,source}-*.log and
Typelior build/editor-formatting-{host,model,writer,ui}-*.log.

[Writer ADR-121](../../fltk-writer/docs/adr/121-reusable-editor-and-environment.md)
sets complete editor/ribbon, file/HTTP, print and optional office object-model
ownership. Only formatting is extracted in this delivery. Dialogs, ribbon,
selection-aware combined action/state, environment hooks and native printing remain
open. Existing Word/DOCX gaps and unrelated full-suite qualification are unchanged.

## Engine checkout moved under FLTK (2026-12-13)

The engine is now C:/devel/zc5/FLTK/turjan-docengine, alongside fltk-writer and
Typelior. Writer source discovery defaults to ../turjan-docengine. The additional
utf8proc hint covers C:/devel/dependencies from this deeper directory without
adding a GUI dependency or changing the engine API, ABI, wire formats or versions.
All 291 checked cross-component documentation links resolve at the new location.

The old full engine tree is retained at build/full-before-fltk-move. A fresh
build/full uses the same external SDKs and installs into build/install-full at
the new location. Active writer/host/DOCX/layout/viewport CMake configurations were
explicitly regenerated; none retains an active old engine-prefix entry. Installed
SDKs and generated source/configuration files were also checked for stale prefixes.
A fresh source-only writer configure finds the sibling engine with no engine-path
override or package-prefix provisioning. Current LibreOffice/user documents are
untouched; this infrastructure delivery does not close their format/layout gaps.

Relocation verification completed: fresh full engine build/install, installed-engine
writer rebuild/install and rebuilt Typelior/render/native-input consumers succeed.
Selected regressions pass **18/18**: engine core 1/1 (0.21 s), installed DOCX 13/13
(109.68 s, headless alongside compilation), writer display contracts 2/2 (1.35 s),
actual-host smoke/native DOCX workflows 2/2 (23.03 s). All display tests were serial
after compilers completed. Logs: build/engine-fltk-*-build.log,
build/engine-fltk-*-tests.log and engine-fltk-move-configure.log. Full layout/viewport
suites were reconfigured but not claimed rerun. Engine 1db7983 and writer 8e94834 are committed/pushed;
SDK 0.42.1 and writer 0.24.0 versions remain unchanged.

## Adjacent supplied PDF/DOCX qualification (2026-12-13)

Twelve same-basename DOCX/PDF pairs were present in tests/libreoffice-tests/documents.
All thirteen reference pages were rendered for review; all used PDF font programs
were embedded. Installed SDK 0.42.1/writer 0.24.0, Windows x64 Release. Test tools
use current supplied copies, not a lossy derivative or a name-specific import path.
One supplied DOCX (btlr-frame-vml) differs from its pinned upstream bytes; it was
preserved/tested as supplied. Do not silently update its pin or call the original
164-case campaign qualified against that changed file.

**2/12 native preservation/editing gates pass**: bnc773061 and xml_space. Both
pass strict import/export, two semantic save/reopen cycles, unchanged native line
geometry, exact recovery, isolated edit/Undo/Redo, edited save/reopen and native
burst typing/Ctrl+A/replacement/Undo in two shared owned FLTK windows.
**10 imports remain open**: nine structured unsupported reports and one parser
rejection (textbox-wps-only, frame integer). Word-rendered input is not established
invalid by that parser error. The repeatable paired runner exits nonzero for these
cases; no expected-unsupported compatibility passes are introduced.

Neither admitted document is certified Word-identical. Visual side-by-side review
shows about 1.1 pt vertical text-box drift for bnc773061 despite both PDFs using
Calibri. xml_space has no authored font/page defaults: Word reference uses Aptos,
while native output embeds Times New Roman, with different margins/tabs/line metrics.
Normalized extracted text matches and both have one page, which does not establish
layout fidelity. No document-name fallback or automatic PDF-font extraction into
the product was introduced.

Detailed local report and comparisons: build/libreoffice-pdf-pairs-20261213/REPORT.md,
reference-contact-sheet.png, case-000/comparison.png and case-009/comparison.png.
The repeated maintained runner produces build/libreoffice-pdf-pairs-repeat2-20261213/report.json
with the same 2 successes / 10 gaps. Both original DOCX and PDF hashes remain intact.
No Word/printer, system mouse/keyboard/clipboard or normal recovery/preferences
were used. These are native engine/widget tests, not a manual application-menu or
all-DPI/IME qualification.

The existing local runner adds --paired-only and optional --native to discover
adjacent references, test edited checkpoints and qualify two-view native input.
The test-only Ctrl+A assertion now checks real main-story/block boundaries, fixing
its invalid multi-paragraph assumption. Existing native fixture campaign passes
10/10 (4.28 s), and an isolated unpaired/default-runner control passes. Product
selection behavior, engine/library ABI and application features are unchanged.

## Persistent LibreOffice fixture location (2026-12-13)

The admitted originals now live in `tests/libreoffice-tests/documents/`: 164
import-directory DOCX files, three older export fixtures and the pinned notice.
Four Word PDFs, Word-resaved DOCX files and original receipts moved intact to
`tests/libreoffice-tests/word-reference/`; aliases/capture inputs live in
`tests/libreoffice-tests/word-inputs/`. Binary data remains ignored locally;
tracked inventory/test code stays in tests/corpora. No private testdocs changed.

All admitted source bytes and capture DOCX/PDF hashes are rechecked after moving.
The four maintained local CMake profiles (host, standalone DOCX, original fixture
suite and 164-case import campaign) use the new explicit documents path. Current
setup commands and PDF/original mapping are in tests/libreoffice-tests/README.md.
Older delivery logs below may retain their original build paths.

Relocation recheck: all 164 pipeline outcomes are unchanged (23 document passes,
141 open import gaps); the separate CTest campaign has 24/165 passes including
its harness guard, 59.92 s. Fixture guards pass 4/4, standalone corpus diagnostics
1/1 and host fixture/harness checks 5/5. Logs: build/lo-relocate-import-tests.log,
build/lo-relocate-fixture-tests.log, build/lo-relocate-diagnostic-tests.log and
build/lo-relocate-host-tests.log. No product code or PDF content changed.


## Word-authoritative import targets and direct cell margins (2026-12-13)

Windows x64 Release; installed Turjan SDK **0.42.1**, writer **0.24.0** and
fltk-utils **0.3.0**. No public model ABI or recovery format change. The installed
DOCX consumer and actual host were relinked against the corrected engine.
Engine `84fc456` and writer architecture decision `14bba6c` are committed/pushed.
See writer [ADR 120](../../fltk-writer/docs/adr/120-word-oracle-corpora-and-lua-direction.md).

### Compatibility campaign, including failures

All **164** direct DOCX entries from pinned LibreOffice commit
`f208a0be42f3ed0b35ffc7b6236d2bc3d59eeb44` import data are admitted with size/SHA256
and source-test provenance. Both actual C++ import regression sources were read.
Total input size is 3,406,610 bytes; no binaries are committed. The wider sw/qa
collection is not claimed integrated. Normal builds/tests never download inputs.

The strict campaign records **23/164 pipeline passes and 141 open import gaps**.
The separate CMake run registers 165 tests: **24 pass (23 document pipelines plus
one harness guard), 141 fail**, 48.11 s. These failures are intentional visibility
of unfinished compatibility work, not expected-failure/unsupported passes.
Logs: `build/libreoffice-import-campaign.log`,
`build/libreoffice-import-campaign/summary.json`, `build/lo-import-ctest-final.log`;
individual CTest reports: `build/libreoffice-import-tests/results/`.
Every native reject/crash/timeout, failed export/model compare or Word-text mismatch
fails. Missing output cannot reuse stale converted files. Word-unverified inputs
remain unverified; our importer cannot establish their invalidity by rejecting them.

Pipeline passes check strict import/export, implemented original/saved body-table
model comparison and a second strict cycle. They do **not** certify full OOXML
parts, Word semantics, layout, pagination or editing. Full Word parity remains
unqualified for all 164 current targets. The original three export-fixture tests
remain separate diagnostic contracts, renamed/labelled `not-word-parity`.

### Actual Word observations and first fixes

Four pinned inputs were opened read-only, saved and PDF-exported by an owned
Word **16.0 build 16.0.20625** instance. Macros were disabled, source copies stayed
unchanged, no existing Word session was attached and the owned instance closed.
Capture artifacts now live under ignored `tests/libreoffice-tests/word-reference/`;
tracked `word-observations.json` retains only source/output hashes, counts and
logical-text digests. The metadata recorder reproduces it byte-for-byte.

- `xml_space.docx`: Word accepts its OPC extension Default in place of a main-part
  Override. Reader now resolves Default/Override precedence correctly, rejects
  duplicate matching declarations and does not fall back past an invalid override.
  Word also distinguishes preserved w:t literal tabs/spaces from default-mode text.
  Reader now applies that policy before canonical byte offsets; reserved xml
  namespace resolution works without an explicit declaration. Two strict cycles
  now match Word's exact logical main-story text.
- `tdf141969-font_in_table_with_style.docx`: pipeline and Word logical text match.
  Initial COM enumeration included a virtual table row/end paragraph; Word-saved
  XML and source both contain three real paragraphs. The oracle uses actual saved
  XML paragraphs and records the four COM entries separately. This was an oracle
  correction, not a document-content fix or permission to discard real blanks.
- `numbering-circle.docx` and `table_width.docx`: Word accepts both; current importer
  rejects remain **Word-confirmed open gaps**. Numbering/direction and legacy/table
  placement require implementation and feature-specific Word assertions next.

Four acceptance receipts and two text matches do not establish full Word fidelity.
No imported VBA ran, and DOCM/runtime/translation support is not delivered here.
The Lua-first native binding and DOCM/VBA-to-Lua sequence follows the user-owned
object-model design v0.3 and ROADMAP phase 7.1, with no second document engine.

### Product regression and actual margin UI

**82/82 ordinary regressions pass**: engine core 1/1 (0.19 s), host 68/68 (90.06 s),
standalone installed DOCX 13/13 (65.64 s). The host uses the final installed engine;
its Python registration was additionally reconfigured/rechecked against the
existing explicit optional reference interpreter. Logs:
`build/lo-import-host-tests-final.log`, `build/lo-import-docx-tests-final.log`,
`build/lo-import-final-host-cmake.log`.
The new Word whitespace policy exposed synthetic fixture strings whose significant
spaces lacked xml:space=preserve; those owned sources now declare their intended
spaces, while their existing text/geometry assertions remain unchanged.

Cell-tab margin inheritance is directly visible, including mixed state; users
can opt out and edit sides without a child Options dialog. Native probes verify
private drafts, unchanged effective other sides, individual mixed-cell values,
unselected cells, Cancel and one Undo. The ribbon entry is **Cell margins...** /
**Celmarges...**. The existing engine margin model/commands remain authoritative.

A final actual-host smoke/capture also passes (24.60 s), serial after compilers.
`build/cell-margin-capture/app.png.cell-margins.png` was visually inspected; labels,
checkbox and four inputs fit. No OS mouse/keyboard/clipboard or user recovery store
is used. Fresh runnable preview:
`build/preview-cell-margins-20261213/typelior.exe`, matching the tested host SHA256
`3b966fdb10fc2e322f43818a081470028bfa181f5ec673234d1cd35242c919a7`.
No new cross-platform or typing-latency claim follows from this increment.

## Word table gestures and real floating placement (2026-12-13)

Windows x64 Release, matching source/installed SDK **0.42.0**, writer **0.24.0**
and fltk-utils **0.3.0** (engine `21bf131`, writer `d22d1e7`, utilities `64bb13e`).
Final host consumes installed utilities, not a source
fallback. See writer [ADR 119](../../fltk-writer/docs/adr/119-real-floating-tables-and-modeless-formatting.md).

The broad regression passes **173/173** CTest entries, serial native/display work
after all compilers complete:

| Suite | Passed | Seconds |
| --- | ---: | ---: |
| Engine core | 1 | 0.41 |
| Writer | 2 | 0.84 |
| Installed layout/rendering | 61 | 103.67 |
| Host | 67 | 97.22 |
| Installed writer viewport | 18 | 24.82 |
| Utility source contracts | 7 | 5.42 |
| Installed utility consumers | 4 | 1.98 |
| Standalone DOCX | 13 | 99.13 |

Logs: `build/table-move-*-delivery-tests.log`. Following that broad pass, additional
source-reorder/leading-table cases and unsupported numeric-coordinate admission
were added. Their final installed floating contract passes (0.51 s), the complete
DOCX suite passes again (13/13, 79.86 s), and the final linked actual-host smoke
passes with captures. Logs: `build/table-move-final-float-tests.log`,
`build/table-move-final-docx-tests.log`, `build/table-move-final-host-smoke.log`.
The source original used for the frozen performance control remains unchanged.
No Word automation, OS keyboard/mouse/clipboard input or user recovery store is used.

Qualified behavior:

- A corner click/subthreshold movement establishes whole-table selection and
  requests a host modeless toolbar, without an authored revision. Right click
  composes that hook with the existing cursor-relative context menu.
- Deliberate drag draws a source-neutral outline and performs one expected-revision
  preflighted body-block move on release; Escape/stale source/read-only cannot publish.
- The opposite square resizes a real floating table, preserves placement/cell IDs,
  and has separate resize/move Undo steps. Synthetic body text visibly wraps beside
  and below the table in `build/viewport/table-controls/floating-table.png`.
- Lower-corner cell selection/rectangular drag works without authored padding;
  actual text/rounded caret bounds retain precedence. Existing gutter/plus/nested/RTL
  and source-invalidation checks remain intact.
- Real table rows/cells/lines/borders are emitted by the shared engine paginator.
  Moving before the first paragraph changes actual body block order, survives strict
  leading-table DOCX roundtrip and restores that order on Undo.
- Recovery v39 roundtrips exactly and rejects foreign/trailing data. Independent
  ZIP/XML inputs inspect real numeric-margin `w:tblpPr` output, not merely a C++
  roundtrip. Unsupported coordinates reject strictly, or are reported/omitted only
  with explicit lossy import; the underlying real table remains.
- The actual host toolbar applies its real Bold callback to the selected table,
  then Undo. Capture `build/table-move-capture/app.png.table-toolbar.png` was inspected.
  The Table property dialog offers None/Around to return the same table to inline flow.
- Generic ModelessPopup source/installed contracts check focus preservation,
  nonmodal/nongrab behavior, ordinary callbacks, outside-event forwarding, Escape,
  dispatcher restoration and owner closure. A guarded show prevents Windows FLTK's
  nonmodal hide/re-show path from resurrecting an orphan popup.

The final actual-host ordinary-document typing control has **1,000** events:
**970 <10 ms**, median **4.8182 ms**, p95 **8.897 ms**, p99 **12.8235 ms**,
p99.9 **23.3319 ms**, maximum **24.6802 ms**. Final source identities/text and
independent cold-layout geometry match. Evidence: `build/table-move-typing/` and
`build/table-move-final-typing.log`. This is a sample, not 100,000-event tail or
floating-document latency qualification; floating dependencies currently use
full pagination rather than the ordinary immediate repair path.

Fresh exact tested preview: `build/preview-table-movement-20261213/typelior.exe`,
SHA256 `8b486b9df28801e077eeacfdb65a4ef46c50499ec842f2108c2497d331f8af6e`.
The preview was copied and hash-compared; it was not started over the user's app.
Initial floating scope: fitting top-level body tables, numeric margin-relative
square wrap. Tall/fragmented tables, floating ownership inside cells/stories,
footnote allocation, multiple columns, mirrored margins, section page changes,
overlapping floats and general Word anchor/stacking/physical-input profiles remain
open. Windows source/native/XML checks do not prove other platforms or Word pixel parity.



## Table selection and design controls (2026-12-13)

Windows/MSVC Release, reusable writer and actual Typelior host. The engine is
unchanged. The new installed table-controls fixture uses a synthetic 3x3 source,
explicit pinned font, owned window and process-local events. It checks:

- Whole-table corner, row/column gutters, modifier-free cells and rectangular drag.
- Source/history invariance during selection, plus one row/column insertion and exact owner Undo.
- Logical zoom 75/100/150 percent, owned-window resize and read-only rejection.
- A replaceable corner context callback with whole-table scope.
- Hidden merged separators, nested corner/column insertion in parent padding and nearby parent row insertion.
- RTL corner ownership and cancellation of obsolete drag after concurrent source publication.

An early inside-gutter hit rule incorrectly captured rounded first-caret positions
in six existing repeated-header/fragment/alignment fixtures. The hit rule now
protects actual text bounds and a 1.25-logical-pixel caret rounding allowance.
Those assertions were preserved; all 18 installed native tests pass after the
correction, including exact typing bytes, source occurrence and strict pixel checks.
Custom selection pointers are separate from resize cursors and own static RGBA
buffers; no desktop input, clipboard, private documents or user preferences are used.

Actual host tests invoke the real border menu and color callback, checking dashed
1-pt colored outside edges, selected-row fill, untouched unselected cells, explicit
no-border removal, source selection, Undo and read-only rejection. Pen setup alone
creates no revision. The existing detailed dialog still qualifies private pattern/
style drafts, Cancel/OK and matching canonical preview. Captured table-design
ribbon and insertion-control images were visually inspected. New local original
MIT SVGs retain exact manifest hashes; normal builds remain offline.

Ignored evidence: build/table-interaction-*.log, build/table-interaction-capture/
and build/viewport/table-controls/. The source and graph formats, renderer, glyph
geometry and normal screen/PDF antialias policy did not change. The corner control
selects; moving/reordering a table and a floating mini-toolbar are not delivered.
Qualification is local Windows display behavior, not arbitrary OS/device parity.

Final matching Windows Release regression: **148/148 CTest entries pass**,
serially after compilation. Core **1/1 (0.15 s)**, writer **2/2 (0.75 s)**, installed
layout/renderer **60/60 (97.99 s)**, actual host/model/recovery **67/67 (72.42 s)**,
installed native viewport **18/18 (17.98 s)**. Evidence logs are
`build/table-interaction-{core,writer,layout,host,viewport}-delivery-tests.log`.
The full captured host smoke also passes; the selected-row fill/design-ribbon
image is `build/table-interaction-capture/app.png.table-design-ribbon.png`.

The actual-host large-input typing regression records **992/1,000 below 10 ms**,
median **3.5021 ms**, p90 **5.0632 ms**, p99 **8.4349 ms**, maximum
**23.4657 ms**. Every event publishes current geometry; source identities/text/
frontier and independent final cold geometry pass. This short control does not
replace the previous 100,000-event SLO population. Its complete CSV and summary
are in `build/table-interaction-typing/`.

Writer delivery **bf25b11** is pushed before the host; engine **2c527df** is
unchanged. The tested executable is copied, not launched automatically, to
`build/preview-table-controls-20261213/typelior.exe`. SHA-256:
`1be4e23b8bc4716cb433fd120a129dfe594317069adec50c394d8697117e3378`. Previous qualified previews remain separate.

## Cell-split structural latency (2026-12-13)

Windows/MSVC Release, same frozen read-only large input with **26,497 paragraphs,
576 tables and 576 image placements**. The baseline reproduces the actual
accepted split chain: detached checkpoint admission, private split, uncached
preflight, expected-revision real split and background current publication. The
revised chain uses LayoutSession::preview and exact copied natural measurements.
Full graph validation and complete pagination remain in both paths.

| Table position | Baseline preflight ms | Reused preflight ms | Baseline accepted-to-publication ms | Reused accepted-to-publication ms | Actual host OK-to-flush ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| First | 5741.85 | 264.959 | 6266.69 | 884.339 | 701.393 |
| Middle | 6043.76 | 299.162 | 6553.59 | 852.887 | 634.076 |
| Last | 6248.33 | 263.512 | 6987.53 | 730.916 | 671.450 |

Headless timing includes candidate admission/edit/commit and polling for current
publication, excludes modal/paint. The separate actual-host probe starts at the
real OK callback, includes status/ribbon refresh and visible paint flush, and
excludes its automated 20-ms modal response delay, initial import/fonts/layout,
physical mouse input and compositor. The runs are separate populations under
local machine load; three samples do not establish p90/p99 or a worst-case bound.

The actual host passes split, independently uncached complete geometry and Undo
at all three positions. Headless checks compare both detached candidate and real
committed snapshots independently with cold layout, then verify every original
paragraph/table/story/serialized value after Undo (normalizing revision and the
intentionally advancing allocation frontier). Original input SHA remains unchanged.
Publication reuses 25,895-25,921 eligible paragraphs while measuring 577-603; image
paragraphs and changed-width contexts retain normal measurement.

The synthetic installed table-performance control requires actual detached-owner
reuse and independently compares changed text/style/cell margins, replacement
fonts before/after publication, invalid dimensions, unplaceable exact-height rows
and successful preview after failure. Previews never change authored state, history
label or ID frontier. Existing native table qualification retains Cancel/OK, one
Undo, row/column/table operations and shared-view topology. The typing probe's final
reference now calls public uncached layout_document explicitly, so optimizing
session.preview cannot weaken that check.

Ignored artifacts: build/cell-split-latency/{baseline-three-positions,reused-preflight,
native-delivery,delivery-phases,typing-delivery}; detailed phase CSV and host CSV are retained there. Build/control
logs are under build/instant-typing/split-*. Private input/content is untracked.

Native coverage also exposed two fractional-DPI LCD tile-repair failures.
They remained reproducible with original live-worker cache retirement, so no
causal claim is made about candidate caching. The live worker retains its original
retirement rules; detached rebinding is explicitly confined to a private preview.
Normal dirty repair now preserves the full tile width, and formatting-mark mode
restores only touched tiles completely. Both strict native repaint/history
controls pass at 125 percent display scale after that writer correction. No
renderer, glyph-coordinate, PDF, font or assertion-tolerance change is retained.

The final native executable also passes a **1,000-event** actual-host typing
control: **997/1,000 below 10 ms**, median **2.6877 ms**, p90 **3.9533 ms**,
p99 **7.0834 ms**, maximum **16.9999 ms**. Every event publishes current geometry;
all original paragraph identities/text/frontier and independent final cold geometry
are preserved. This short control does not replace the earlier 100,000-event SLO
population or establish new p99.99 evidence.

Remaining costs are explicit: detached checkpoint cloning, general full-graph
validation, repeated candidate/real command execution and complete page placement.
This increment does not implement table-local incremental reflow, async modal
preflight, full-cache reuse for field/note/complex-section profiles, or a structural
10-ms target. Pending/no ordinary-flow trace falls back to uncached preview.

Final matching source/installed Windows Release regression: **147/147 entries
pass**, run serially after every compiler finishes.

| Suite | Passed | Time | Ignored evidence log |
| --- | ---: | ---: | --- |
| Standalone core | 1/1 | 0.06 s | build/instant-typing/split-delivery-core-tests.log |
| Writer contracts/example | 2/2 | 0.75 s | build/instant-typing/split-delivery-writer-tests.log |
| Installed layout/renderer | 60/60 | 73.08 s | build/instant-typing/split-delivery-layout-tests.log |
| Source application/model/recovery | 67/67 | 65.39 s | build/instant-typing/split-delivery-host-tests.log |
| Installed native viewport/input | 17/17 | 16.40 s | build/instant-typing/split-delivery-viewport-tests.log |

Dependency delivery: engine **2c527df**, writer **6f76df8**, pushed before the host.
The new executable is copied into build/preview-cell-splitting-20261213/typelior.exe
without launching it. SHA-256:
`f804d50ed5f3c72acc95c08d763fbf9fc3572520d1b5e939a5ca1fa91a3c4c0d`.
The preceding 100,000-event executable remains separately retained.

## Responsive typing SLO qualification (2026-12-13)

Engine **0.41.0**, writer **0.23.0**, Windows **Release**, source and installed
consumers. The frozen private input has **26,497 paragraphs, 576 tables and 576
image placements**. Original input remains read-only/untracked. Logs, complete CSV,
input fingerprint and the exact qualified executable remain in
`build/instant-typing/`; private document prose is not part of this repository.

Hans revised the first target from p95 to **p90 <10 ms** on 2026-12-13; the other
targets remain **p99 <30 ms, p99.9 <50 ms and p99.99 <150 ms**. The completed
**100,000-event** actual-host run records nearest-rank observations:

| Quantile | Observed ms | Goal ms | Result |
| --- | ---: | ---: | --- |
| p90 | 8.7902 | <10 | Pass |
| p99 | 15.8599 | <30 | Pass |
| p99.9 | 26.6370 | <50 | Pass |
| p99.99 | 48.7829 | <150 | Pass |

**93,236/100,000 (93.236%)** events finished below 10 ms. Median **4.4908 ms**,
diagnostic p95 **10.9143 ms**, maximum **56.9744 ms**. The original p95 <10 ms
criterion was not achieved; it is not silently described as passing. No outliers
were removed. Every event published current layout immediately. Balanced input
restored all original paragraph text/identities and the allocation frontier; final
geometry matched the independent uncached paginator.

The measurement starts at process-local native text/Backspace event entry and ends
at the owned FLTK paint flush. It includes the actual ribbon, style dock, selection
callbacks, system fonts and isolated automatic recovery. Top/middle/end ordinary
body paragraphs receive balanced 64-character insert/delete bursts, including line
and page reflow. Physical keyboard/OS input-queue and display compositor delay are
outside scope. This is an empirical local Windows result, not a hardware-independent
service guarantee or a Word-rendering equivalence claim.

An additional isolated control replaces one ordinary paragraph with **1,900 ASCII
characters**, preserving the original file. Of its 1,000 events, **384** target
that long paragraph: median **13.3571 ms**, p95 **20.2948 ms**, p99 **28.2699 ms**,
maximum **33.7146 ms**, with **2/384** at or above 30 ms. Source/frontier and final
cold geometry pass. This is a separate longer-paragraph diagnostic, not enough
samples to qualify its own p99.99 or a promise of an absolute 30-ms maximum.

Implementation: ParagraphRegistry shares standard 256-reference blocks between
revisions; a controlled text write copies the root block references and one
changed block. SharedVector isolates metadata and derived page/line payloads.
Fixed-write-set text validation, immutable registry positions, frozen natural
measurements and restart/suffix convergence reuse the existing paginator. The
writer refreshes directly from the committed notification, repairs physical strips
in retained **256-logical-pixel** tiles and retires offscreen changed tiles.
Unchanged status/ribbon work is coalesced. Font resolution, antialiasing and authored
content are preserved.

Recovery requests remain revision-complete and coalesced. Serialization starts
after 500 ms of quiet input or a one-second maximum pending age; explicit flush
and teardown bypass that wait. Durable completion takes additional encoding/I/O
time. A crash can lose that pending interval plus in-flight work. Sustained-input,
urgent-flush, retention and teardown-drain tests qualify this scheduling behavior.

Verification: **160 CTest checks** passed for the shared-block implementation
(core 1, writer 2, host 67, installed layout 60, viewport 17, DOCX I/O 13). Inline
layout controls independently cold-compare **520** individual grow/shrink edits.
Sixteen narrow-strip paint mutations compare retained and fresh renderers. An
additional red/green core regression rejects text that reverses a contents-index
extent: indexed documents retain complete graph validation/general invalidation.
After that guard and restoring the final paint route, core 1, writer 2, canonical
output/PDF 2 and viewport 17 checks pass again. The rebuilt host also passes a
fresh 1,000-event source/current-layout/cold-geometry control. The original input
fingerprint remains unchanged.

Two earlier completed 100,000-event runs recorded p95 **15.0682** and **14.0542 ms**;
all source/cold-layout assertions passed, but the original p95 goal remained open.
The shared paragraph blocks reduced that to **10.9143 ms**. A later combined
small-tile/alternative-raster experiment regressed painting and was **reverted**;
its timing samples are not attributed to the qualified implementation. The exact
100,000-event executable is preserved for the preview.

Preview: `build/preview-responsive-typing-20261213/typelior.exe` is a byte-for-byte
copy of the executable used by `host-blocks-100k`. SHA-256:
`d098c642031c6bcf477f59d34695c3e3d60561a7d22b37c70188f3efe7a03c0a`. Its readme states measured scope; no normal user
application is launched automatically.

Dependency commits: engine **b4843af**, writer **8acea68**; both are pushed before
the host qualification delivery.

Limits: the fast profile is ordinary one-column body/table layout. Global fields,
contents indexes, notes, lists, headers, mixed sections/columns, mirrored margins,
object-dependent text, cell-height changes and oversized restart work retain the
general worker route. Paragraph split/join and Undo/Redo also retain general
validation/layout; this campaign qualifies character insertion/deletion within
paragraphs and resulting line/page flow. The corpus contains extensive repetition;
equally large unique prose and every font/document profile remain unqualified.
DOCX roundtrip and Word parity retain their independent scopes.

## Large-document compatibility and latency (2026-12-12)

SDK **0.40.0**, writer **0.22.0**, Windows **Release** source and installed
consumers. The two private references contain respectively **59 paragraphs,
4 image placements** and **26,496 paragraphs, 576 tables, 576 image placements**.
The large input repeats one decoded 512-square PNG and many paragraph patterns;
cache effectiveness here must not be generalized to equally sized unique prose.
Original DOCX/PDF files remain read-only and untracked. Private artifacts and logs
are under `build/large-document-compatibility/`.

Implemented: solid paragraph backgrounds, inherited/direct automatic-spacing
flags including false overrides, validated binary-MIME PNG/JPEG resources,
unique-resource image budgets, shared decoded/exported/recovered pixels, immutable
published registry indexes, bounded worker paragraph measurements, reusable
immutable HarfBuzz fonts, grouped DOCX source-position lookup and reduced table
width fitting. No source text, fonts, margins or image dimensions are changed to
obtain a faster baseline. Native automatic paragraph spacing currently uses a
one-em HTML default, not every Word compatibility-specific rule.

Actual local measurements (milliseconds; descriptive samples, not an SLA):

| Phase | Before optimization, large | Qualified, large |
| --- | ---: | ---: |
| Recovery decode | 21,998 | 322 |
| Full uncached layout | 192,270 | 7,516 |
| Initial worker layout, empty measurement cache | not isolated | 461 |
| Single text transaction | 61 | 58-72 |
| Text edit through current worker publication | not isolated | 536-651 |
| Owned two-view text event through paint flush | not isolated | 609-778 |
| DOCX export | 28,000-30,000 in intermediate runs | 827 |

The short reference measures **15-19 ms** from edit through publication and
**35-54 ms** through owned two-view flush. Each timing harness uses five ordinary
text edits, excluding object-replacement paragraphs as its timing target. The
separate native input probe retains object-adjacent burst typing. Phase timings
exclude subsequent independent cold-reference comparisons. Visible-input timing
includes widget polling/painting, but excludes physical keyboard/display latency
and application ribbon/status/recovery work. These are Release binaries; remaining
large-input delay is architectural, not debug overhead. Full pagination, graph
copy/validation and retained output copying still happen on each revision.

Acceptance evidence:

- Both original and edited routes pass **three strict DOCX generations**. The edit
  changes ordinary source text/formatting and all picture widths through normal
  commands, then verifies Undo/Redo. Independent ZIP/XML inventory checks every
  paragraph, complete table-cell topology, all physical image extents, resource
  dimensions and canonical decoded pixels. Original DOCX SHA-256 values remain unchanged.
- Short-reference geometry and all **11 page rasters** remain identical within
  each three-generation route. Large-reference source offsets, line breaks,
  page assignment, vertical metrics and widths remain identical. Its first save
  applies the already documented integral percentage-grid normalization: maximum
  horizontal text shift **0.599956 twip = 0.030 pt**. Subsequent all-page geometry
  is byte-identical; seven stratified page rasters also agree between generations
  two and three. Do not describe the first large save as pixel/geometry identical.
- The large file has **769 native pages versus 768 in Word**; the short reference
  has **11 versus 10**. All short pages and seven stratified large pages are visually
  compared with the supplied Word PDFs. Figure grouping, line metrics and page
  breaks still differ. The large visual campaign is sampling, not an inspection
  of every one of its pages. No actual Word reference hash was replaced.
- Cached and independent uncached output agree across every retained page,
  paragraph/source span, line/glyph/caret/cluster and table/frame/border geometry.
  Font-resource replacement, Undo, cancellation and exact snapshot publication
  remain guarded. Core tests include mutable copied registries and reconstruction
  at the exact former state address to reject stale-index address reuse.
- Two owned native windows pass burst typing, whole-document Ctrl+A,
  replacement/Undo, current shared revisions and strict save/reopen for both
  inputs. The large native probe exposed a valid canonical export above the former
  million-node parser cap; the finite cap is now two million. Independent boundary
  cases admit slightly over one million and reject over two million; byte/depth,
  DTD and package caps remain unchanged.
- Conditional recovery v38 preserves internal resource sharing while validated
  admission isolates borrowed pixels. Isolated durable publication reopens exact
  bytes. Negative cases reject self/dangling image references, unknown paragraph
  IDs, invalid flags and non-RGB fill. Older format controls remain passing.
- The current Cairo 1.18.6 backend appends duplicate XObject names for repeated
  same-page image surfaces. Occurrence-specific surface views share one converted
  pixel backing and avoid this ambiguity without PDF byte rewriting or a Cairo
  fork. Synthetic repeated-picture exports check dictionary uniqueness twice.
  Final private PDFs are strictly parsed on every page, count all **4/576** image
  draws, and retain DOCX bytes, all-page geometry and the independently sampled
  pixels from before this rendering correction.
- Earlier real-file strict-render regressions remain passing: evaluation **2/43**,
  memo **7/218**, book **309/4803**, structured report **11/225**, equal-column
  document **1/42**, scientific document **4/53**, sidebar document **4/23**
  (pages/paragraphs). All report zero layout issues.
- Matching source and installed static consumers were rebuilt. All **159 CTest
  entries pass**: source application/model/native **67**, installed layout/PDF
  **59**, installed viewport **17**, installed DOCX **13**, writer **2**, core **1**.
  Tests use synthetic inputs and owned paths/windows; no system clipboard/input,
  user Word session, normal preferences or ordinary recovery database is accessed.

Per-source designs and writer [ADR 116](../../fltk-writer/docs/adr/116-large-document-measurement-reuse.md)
record ownership and the Make or Reuse Open Source decision. This delivers bounded
read/edit/write support and substantial latency reductions for these references,
not full Word pagination or Word-level large-document editing latency. Next work
is incremental page reflow and cheaper transaction validation/copying, followed by
a longer host-level typing campaign on documents with less repeated content.

## Margin-sidebar document acceptance (2026-12-12)

SDK **0.39.0**, writer **0.21.0**, Windows source and installed consumers.
The private reference has fourteen body paragraphs, two editable rectangular
sidebars with four paragraphs, three footnotes and a PAGE footer: 23 canonical
paragraphs in total. Its Word PDF has three pages. Originals remain read-only
and untracked; private artifacts are under `build/data-essay-compatibility/`.

Implemented: margin-relative physical origins, upright reflected rectangles,
fixed extents/insets, theme-to-RGB fill/outline normalization and retention of the
automatic-hyphenation setting. Page-local exclusions stabilize alongside page
fields within eight immutable trials. Earlier source text and a continuation
starting on the preceding page wrap beside a later source anchor. End-of-paragraph
anchors follow their final physical line. Existing footnote reservation, source
ownership, page rendering and widget editing remain the authorities.

Acceptance evidence:

- Original and edited routes each pass three strict DOCX generations, with four
  native pages, 23 paragraphs and zero layout issues. Independent ZIP/XML inventory
  retains every body/sidebar/note/footer paragraph, both physical origins/extents,
  automatic-hyphenation setting and frame ownership. Every independent story is
  edited, undone/redone, saved and recovered; moving a sidebar also uses the
  ordinary command/history path.
- Retained line geometry and independently rendered Poppler pixels are identical
  on **all four pages** across each route's three generations. Raw unclipped frame
  ink fits its fixed extent; authored trailing empty paragraphs are allowed without
  inventing visible ink. This establishes preservation, not Word pixel equality.
- Synthetic OPC checks cover theme RGB and no duplicated VML fallback; negatives
  reject mixed origins, visible effects, actual autofit, rotation, missing theme
  colors, empty RGB, tint and transparency. Conditional checkpoint v37 retains
  margin/reflection flags and hyphenation policy with identity validation; older
  documents keep their previous encoding.
- Two owned native windows pass pointer/burst typing, whole-document Ctrl+A and
  replacement/Undo, plus selection/replacement/Undo in **all six nonempty secondary
  stories**: both textboxes, three footnotes and the footer. The shared revision
  and strict save/reopen are checked. No OS clipboard/input, user Word instance,
  preferences or ordinary recovery store is accessed.
- Earlier private strict-render regressions pass: evaluation 2 pages/43 paragraphs;
  memo 7/218; book 309/4803; structured report 11/225; equal-column short document
  1/42; scientific document 4/53. All report zero layout issues.
- All **155 CTest entries pass**: source application/model/native **64**,
  installed layout/PDF **59**, installed viewport **17**, installed DOCX **12**,
  writer **2**, core **1**. Matching static source and installed consumers were
  rebuilt before the campaign. Final native qualification covers all six secondary
  stories; the final repeat-save campaign uses fresh isolated output directories.

Visual inspection compares every native and Word page. Both sidebar colors,
origins and fixed boxes match the reference appearance; text remains visible and
returns below each box. **Word layout remains different:** dictionary-selected
automatic hyphenation is not implemented. Retaining its setting does not produce
Word's breaks, and font/line metrics still differ. The final body word continues
onto native page four, whereas Word fits the document on three pages. No authored
font, margin, anchor or paragraph is changed to force a page-count match.

Mixed section vertical margins, two simultaneously usable wrap sides, visible
shape effects, arbitrary transforms/origins and general automatic hyphenation
remain outside this bounded profile. Designs accompany changed sources; writer
ADR 115 records the Make or Reuse Open Source decision with no new dependency.


## Scientific-document acceptance (2026-12-12)

SDK **0.38.0**, writer **0.20.0**, Windows source and installed consumers.
The private supplied reference contains 53 body paragraphs, eleven structured
OMML expressions, 27 bookmarks, one externally linked picture without embedded
pixels, and two authored alternative font families. Its accompanying Word PDF has
four pages. Originals remain read-only and untracked; SHA-256 values match their
initial values. Private artifacts are under ignored
`build/science-document-compatibility/`.

Implemented: fractions, superscripts/subscripts, indexed roots, arrays retaining
empty rows, display containers/centering, real HarfBuzz MATH constants and vertical
glyph variants, offline image URI retention/placeholder and square/largest body
wrapping, standard fontTable/altName policy, inherited/direct hyphen suppression,
and informational normalization of inactive section protection. Source XML and
installed fonts are never translated into an image or downloaded resource. Formula
editing remains the existing whole-AST set_math API; a visual equation composer is
not delivered by this increment.

The actual Word comparison exposed and corrected character-style toggle semantics,
complex-script toggle comparison and ordinary maximum paragraph spacing. Empty
array rows now reserve exact natural face metrics. These are generic rules with
independent synthetic controls, not private-document offsets or font replacements.

Acceptance evidence:

- Original and atomically text-edited routes each pass recovery and three strict
  DOCX generations, with four native pages, 53 paragraphs and zero layout issues.
  Independent ZIP/XML inventory retains every plain paragraph, all eleven semantic
  formula trees/display container, both font alternatives and the exact offline
  image relationship. All 27 bookmark names and paragraph/UTF-8 endpoints survive.
- Both routes retain exact line geometry and independently rendered Poppler pixels
  on **all four pages** between generations. This proves stable roundtripping,
  not pixel equality with Word. The separate scientific harness verifies formula
  replacement, deletion, Undo/Redo, edited recovery, inherited-false override and
  long wrapped source continuation across pages without gaps/duplication.
- Two fixture-owned native views of the complete original pass pointer/burst
  typing, Ctrl+A, replacement/Undo, shared revision and strict save/reopen. No user
  Word instance, normal recovery/preferences, OS clipboard/input or external HTTP
  target is used.
- All **151 current CTest contracts pass**: source application/model/native **61**,
  installed layout/PDF **59**, installed viewport **17**, installed DOCX **11**,
  writer **2**, core **1**. The first broad layout run passed 57/59; its old cell-link
  assertion still required additive 100+100 spacing. After correcting that expected
  gap to max(100,100), the affected layout and dependent independent PDF controls
  both pass. No unrelated successful suite was needlessly rerun.
- Earlier private document regressions still pass strict rendering: evaluation
  2 pages/43 paragraphs; memo 7/218; book 309/4803; structured report 11/225;
  equal-column short document 1/42. All report zero layout issues. Timings and
  unredacted local inventories remain only in ignored artifacts.

Visual QA inspected all native and Word pages. Text and formulas are visible,
wrapping returns below the offline picture, and no clipped/overlapping source ink
was found. **Word layout is still not exact:** mathematical argument sizing and
operator spacing differ; some line/page breaks remain different. For example,
Word keeps the final bullet on page three while the native version continues it
on page four. The font/argument policy must be refined independently; matching
four pages is not a Word-equivalence claim. General equation alignment/assemblies,
embedded font files, cached linked pictures, other wrap sides and arbitrary rich
floating-object combinations remain outside this bounded profile.

Designs accompany every changed source. Writer ADR 114 records Make or Reuse Open
Source: reuse existing HarfBuzz MATH and Cairo, add compact canonical box/flow
composition, and keep OS font choice in the host. No new external dependency or
build download is introduced.

Ambition: become equivalent to or better than Microsoft Word as a native standalone
word processor. This is a product target, not a claim about today's preview. Track
each capability and its measured evidence; a successful small fixture does not
prove equivalence for arbitrary documents. No essential function may require a
proprietary SDK, commercial component or external cloud service.

The qualification scope is declared word-processing workflows: writing, document
structure, typography, tables/illustrations, review, compatibility and publishing.
It does not require copying Word's complete feature inventory. Native shape drawing,
SmartArt, flowchart/diagram design, chart authoring and 3D/presentation tools are
outside the core product plan. Externally produced illustrations and document-layout
text boxes remain in scope. Excluding native authoring does not waive explicit
import preservation/loss-reporting contracts. See the
[product focus and capability map](INTERFACE-CAPABILITIES.md#product-focus).

| Axis | Evidence required | Current state |
| --- | --- | --- |
| Editing correctness | Unicode/IME/selection/undo, multiple windows, interruption/recovery tests | Basic native editing/shared history/recovery and selected-character Home controls pass; real OS IME/clipboard and richer formatting remain open |
| DOCX compatibility | Declared supported profiles, both-direction roundtrip, no silent loss | Declared initial reader/writer plus synthetic/public-pinned and explicit local roundtrips; broader Word document/layout coverage remains open |
| Layout fidelity | Word-version/font/settings-pinned lines/pages/object geometry | Selected offline Word baselines for paragraphs/tables/pagination/alignment/cell options; no global layout equivalence |
| Typography | Explicit book rules, reproducible line breaking, hyphenation, justification and embedded-font PDF | Basic headless flow and canonical embedded-font PDF pass; book typography/hyphenation pending |
| Rich documents | Interacting tables/floats/text boxes/stories/notes/fields | Nested/spanning table editing, sizing, properties, appearance and bounded pagination pass; full image/frame/field/floating layout remains open |
| Review | Comments/replies, author-attributed tracked text/format changes, accept/reject roundtrip | Transient range attachment tested, not review metadata |
| Performance | Documented hardware/fonts/data; warm p50/p95, startup, memory and incremental-vs-full correctness | Bounded 1024-cell/four-page diagnostic measurements; representative long-document p95/memory qualification remains open |
| Automation and AI | Scheme object API, safe grouped edits, optional host-selected AI providers, stale-result handling | Stale proposal contract tested; runtime/provider pending |
| Maintainability | Source/design/API docs, reproducible independent builds, portable package checks | Installed core/view/shaping/layout checks pass; platform/release qualification pending |

Word compatibility and our own typographic profile get separate expected outputs.
Deliberate improvements must have named behavior and fixtures; unexplained layout
differences are not automatically improvements. Pixel overlays complement semantic
and geometry comparisons, never replace them. Word is optional reference equipment;
mandatory build/use/tests remain independent of it.

The initial proposed large-document target is warm local-edit p95 <= 30 ms on a
documented 300-page fixture. It has not been met or measured by this shell. Further
targets need defined datasets/machines and a captured Word comparison before claims
of being faster, smaller, more robust or typographically superior can be made.

Current scoped phase 2 evidence, build matrix and phase 3 entry gate are consolidated
in [phase 2 results](ROADMAP.md#stage2-phase-2-results-and-phase-3-entry-gate). Reference captures remain distinct from
actual writer DOCX/layout equivalence.

The initial step 3.1 body profile now has actual full line/page flow, hit/selection
geometry and canonical bitmap/PDF proof; see [current progress](ROADMAP.md#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered).
This establishes bounded native-engine evidence, not Word layout equality or an
interactive paginated editor. Advanced object/review and performance gates stay open.

Dependency delivery: engine **36d0319 (0.38.0)** and writer **68d02e0 (0.20.0)**, both pushed before the host. Qualified preview: `build/preview-scientific-20261212/typelior.exe`; it is copied byte-for-byte from the tested source application and is not launched automatically.


## Actual installed-font evidence

Windows SDK 0.3.1 qualification adds two app tests: resource discovery/replacement
and actual Home font selection. Source/installed apps pass 17/17 each. Model 9/9,
layout/PDF 9/9, native 4/4 and engine/installed core contracts also pass. The optional
independent font proof checks embedded Arial's four faces, Unicode and authored
point sizes; screen/PDF mean raster error is 0.419/255 and variable Bahnschrift
0.255/255. Main/Font light/dark and actual Arial captures are visually reviewed.
These are synthetic Windows cases, not every-font/script/performance evidence.

## Font-style fallback correction

Forced bundled regular-outline fallback and actual Century (when installed) now
have PDF Unicode/embedding/nominal-size checks and a <1/255 raster mean error bound.
The explicit oblique PDF matrix is checked separately: the initial global raster
tolerance alone did not catch a reversed slant found during visual inspection.
Final fallback/Century errors are 0.635/255 and 0.679/255. Real Arial variants remain
unsynthesized; actual Century Home B/I callbacks use the resolved engine face.

## Font picker versus embedding extension evidence

The independent chooser tests actual search/commit/cancel/outside behavior, shared
MRU with independent selections, clipped visible-row drawing, themes, host teardown
and a separately installed consumer. Typelior's actual popup probes additionally
assert unchanged snapshots/resource generation on browsing, correct confirmed
selected-character commands and restoration of nested style modals. Actual light/
dark row captures use canonical font bytes, with optional installed-OS coverage.
The Anathrion custom menu/interactive drawing contract is design only; its public
hooks/acceptance fixture are not implemented or qualified by these tests.

## Theme feedback qualification (2026-12-01)

Windows/MSVC Release: updated source/installed app suites pass 17/17 each, chooser
native/example 2/2 and installed consumer 1/1, ribbon native/installed 1/1 each.
Chooser tests verify a visible glyph, actual native arrow versus insertion cursor,
hover pixels/clearing in both palettes and unchanged selection/callbacks without
moving the desktop pointer. Actual Home light/dark captures show hovered canonical
rows and matching launcher marks; the production PDF retains embedded fonts and
Unicode. Only synthetic explicit paths are used. No Word equivalence is asserted.

## Font appearance and local repaint qualification (2026-12-01)

Windows/MSVC Release: app source/installed 17/17 each; standalone core-only model
9/9; layout/PDF 9/9; viewport/editing/repaint/output 4/4; engine core/full and independent
core consumer 1/1 each. CSS native 3/3 and installed consumer 1/1; ribbon native and
installed 1/1 each. Actual Home light/dark/narrow/Font-dialog captures and the Home
embedded-font/Unicode PDF are reviewed.

Real font callbacks and direct Font OK/Cancel are tested. v5 appearance roundtrips
with/without definitions; prior fixtures/legacy encodings remain exact. Independent
PDF operators retain 14/9.1 pt and opposing baselines; Poppler mean error is about
0.197/255 with explicit red/yellow pixels. Actual paint-only cache changes/clear,
strict partial/full equality and a bounded caret at 125% DPI pass. Observed typing
damage is 2340/622336 logical pixels and retained RGB 2552640/2859840 bytes; this is
a fixture result, not a production latency/large-document benchmark.

Source-sidecar/local-link checks and new C++ compiler diagnostics are checked.
Only synthetic/explicit paths are used. Scope/Word/locale/accessibility limits are
recorded in [capabilities](STYLE-CAPABILITIES.md).

Case conversion additionally preserves interior bookmark/field anchors and both
old/new live ranges through UTF-8 length changes. Core-only fixtures cover shrink,
growth and inverse history. The canonical transformation retains span styles and
range identities without publishing a temporary delete/insert state.

An additional MSVC AddressSanitizer source build completes the synthetic application
smoke with no sanitizer report (36.2 s, explicit 60 s harness bound). Its ordinary
20 s CTest budget is insufficient under instrumentation. An earlier unbounded
paragraph-modal probe could consume its timer before native show completed; it
now retries for its own modal. This is not a qualified sanitizer build of third-
party DLLs, a race detector or a performance result.

Extra-window callbacks are detached before deferred destruction; a closing view
notification is exercised explicitly. Unexpected smoke command errors propagate
with workflow stages instead of blocking inside native alerts. State-poll timers
schedule after completed work, avoiding catch-up refreshes after slow callbacks.

Open investigation: one earlier ordinary UI smoke reported "Paragraph has no owning
story" during paragraph formatting. Five subsequent consecutive focused runs, both
final 17-test suites and the instrumented smoke passed. The precise cause of that
particular failure has not been isolated; passing repetitions do not prove its
resolution. Keep the workflow-stage diagnostics for a future reproduction.

## Native dropdown consistency (2026-12-01)

CSS native 3/3 and installed 1/1; fontchooser native/example 2/2 and installed 1/1;
ribbon native/installed 1/1 each. Tests retain editable values, cancel a real CSS
menu with Space/Escape, check that its pressed state clears, open the font arrow
on mouse press and retain callback/MRU state through cancellation/drag/release.
A field-only repaint must preserve visible arrow pixels. Actual Home light/dark
captures and the existing PDF/Unicode proof qualify app composition. Native widget
implementations remain; no engine/checkpoint/SQLite format changes are introduced.

Final Windows/MSVC source and installed app suites pass 17/17 each. Source-sidecar
and local documentation links are checked. The earlier intermittent UI observation
above remains recorded; this appearance update does not claim to resolve it.

## Reusable color and font presentation (2026-12-01)

The separate color component's native/example tests pass 2/2; its installed consumer
passes 1/1. Actual fixtures cover palette selection/filtering/cancel, integer 0-255
RGB, invalid/valid hex, exact white/black via mouse and keyboard, More colors inside
a parent modal, anchor deletion and construction/translator failure restoration.
Ribbon source/installed fixtures cover specialized Alt+Down dispatch and native
fallback. Home opens actual text/highlight palettes, selects red/yellow, cancels in
dark mode with unchanged canonical snapshots and reverses the character history.

Explicit Home/palette/private Font and Standard/Custom captures qualify Windows
presentation, including natural-size centered preview and caption baseline. No
engine/checkpoint/SQLite format change is involved. Book tracking/scale/kerning
authoring remains open; earlier intermittent UI observations remain recorded.

Final Windows/MSVC source and installed app suites pass 17/17 each. The actual
Home output check retains embedded fonts and searchable Unicode PDF text. The
new component's native/example 2/2 and installed 1/1 plus ribbon source/installed
1/1 each pass; per-source designs/local documentation links are checked.

## Modal dropdown stacking and size choices (2026-12-01)

The reported color-popup failure was reproduced before the fix: the new native
fixture failed because the palette did not become the active modal. Font/color
popups now follow FLTK's own modal-menu construction. Synthetic large modal-parent
fixtures assert active modal identity, Windows GW_OWNER and popup-above-parent
ordering after raising the parent with SetWindowPos. Closing restores the parent
and releases the grab. This qualifies native stacking rather than inferring it
from an isolated popup image; no desktop/user-document capture is used.

The actual style integration requires editable native Fl_Input_Choice size fields,
publishes a menu selection through the native callback and accepts decimal-comma
input while retaining empty/inherit, cancel, preview and canonical history checks.
Updated light/dark synthetic dialog captures show visible point-size arrows.

Windows/MSVC source and installed application suites pass 17/17 each. Each chooser
passes native/example 2/2 and installed-consumer 1/1. The Home output proof retains
embedded fonts and searchable Unicode text in PDF. Source sidecars and local
documentation links are checked. Non-Windows behavior, Word parity and the earlier
unresolved intermittent paragraph-formatting observation remain unqualified.

## Font tab and canonical effects (2026-12-01)

The Font page now uses visible native family/face/point lists, full text/underline
color buttons, illustrated underline choices and three columns of tri-state effect
checkboxes. Highlight remains on the ribbon. Actual native probes enforce all four
exclusion pairs, apply the resulting canonical properties and retain Cancel/undo.
Light/dark synthetic captures were visually inspected.

Pinned-font output covers 18 underline profiles, separate underline ink, shadow,
contour/opposing relief, simple display capitals and synthetic small capitals.
Hidden text retains zero-width logical endpoints and is absent from default PDF.
Original variable-width UTF-8 is unchanged; Poppler verifies Cairo ActualText
extraction where pypdf does not interpret it. Independent PDF/RGB mean difference
is 1.721/255 with ink bounds agreeing within one pixel; 4691 blue underline pixels
are independently detected. These tolerances qualify this dense synthetic profile,
not Word typography or arbitrary rendering.

Windows/MSVC source and installed-package app suites pass 17/17 each. The installed
qualification uses build/installed-font-tab because the existing installed EXE was
open; that application was left running. Headless model 9/9, layout/output 9/9,
viewport/repaint 4/4, writer native 2/2, chooser native 2/2 and installed 1/1 pass.
Core, full and installed core-only engine fixtures pass 1/1 each. v1-v6 payload
roundtrips retain older encodings; new effects also publish/reopen through SQLite.
Source designs and local documentation links are checked.

The ASAN synthetic native smoke passes in 64.8 seconds with an explicit 150-second
harness and the MSVC ASAN runtime on the child PATH. The earlier 60-second run
expired before completion; added stage markers show progress through table editing
and normal window close. No ASAN finding was reported. External static dependency
libraries are not instrumented. Ordinary native smoke remains around four seconds;
this is not a representative performance benchmark.

Font-designed OpenType small caps, richer hidden visibility/structure, locale
casing and Word parity remain open. The earlier unrelated intermittent observation
above remains recorded. See the shared roadmap and ADR-054.

## Docked styles and physical screen sampling (2026-12-02)

The Styles launcher now opens the existing fltk-dock component. Native smoke
checks docking, floating, redocking and owner-close with the floating pane still
open. Preview browsing preserves the same document snapshot and document font
generation. Right-click/keyboard context actions and row dropdowns share stable
keys; real Apply, Update, Modify/Cancel, gallery membership, usage navigation,
custom deletion and Undo are exercised. Nested-table usage order is covered by a
headless fixture. Explicit off remains distinct from inherit even when it equals
the current base. Linked/character styles and disjoint selection are not simulated.

Rendering inspection found disabled hinting and blue-gray automatic ink. SDK 0.5.1
uses automatic black and offers hinted gray/LCD RGB/BGR for physical screen use.
The writer follows Windows ClearType order and retains the same canonical advances.
Portable grayscale exports keep unhinted design outlines. Applying screen hinting
to export rasters initially exceeded the dense PDF comparison threshold (2.127/255);
separating the screen profile restored it to 1.893/255 without loosening the test.
Per-page geometry, embedded fonts, original Unicode and underline ink checks pass.
Exact installed Times New Roman 12pt samples at 100/125/150/200 percent DPI were
visually compared without image resampling. This is not Word pixel-equivalence.

Windows/MSVC ordinary source Release and installed-package app suites pass 17/17
each. Layout/PDF passes 9/9; native viewport/partial repaint passes 4/4, including
new paint-only effects and underline color. Ribbon and dock source/installed
consumers pass 1/1 each. Engine core/full/installed core-only each pass 1/1.
The synthetic capture harness exits 0 in 5.33 seconds and its docked/floating/dark
artifacts were inspected. Both ordinary Release and installed-font-tab executables
were rebuilt; no normal recovery data was opened during qualification.

The source ASAN native smoke exits 0 in 126.1 seconds with a 150-second limit and
the explicit MSVC runtime PATH. It includes the new pane teardown/preview/menu
lifetimes. External static dependencies remain uninstrumented; elapsed time is
not a performance benchmark. Source designs and local documentation links pass.
The prior unrelated intermittent paragraph-formatting observation remains open.
Panel/gallery preference persistence, accessibility, non-Windows, calibrated text
gamma/per-monitor LCD geometry and full Word parity remain unqualified. See
[ADR-055](../../fltk-writer/docs/adr/055-style-pane-and-context-actions.md) and
[ADR-056](../../fltk-writer/docs/adr/056-screen-font-sampling.md).

## Native style interaction regression and placement (2026-12-02)

The user's hover/resize report was reproduced before fixing: twenty idle refreshes
changed a row's position (scroll-origin feedback). The next strict partial/full
capture failed because dock framing erased all content before only one damaged
row repainted. The former list-widget composition is superseded by Fl_Table with
fltk-cell 0.1.1 renderers; fltk-dock 0.2.1 preserves partial child pixels.

Four focused native cases at process-local 100/125/150/200 percent scale now pass.
They exercise actual cell and native menu hits, hover without Apply, menu Cancel
without release activation, wheel scrolling, drag-out cancellation, repeated
status refresh, main/floating resize/move, float/redock, both themes, preview
images and a 1000-style registry retaining the same native widget count. Partial
captures must equal forced full repaints byte for byte. Footer controls remain
inside their panel with fixed heights. Visible previews do not expand document
font generation. Native menu timers retry queued activation events and are removed
before their stack bindings expire. Theme tests redraw all participating windows,
matching the process-global FLTK palette contract.

Source Release and installed-package app suites each pass 21/21, including the
four new cases and Escape regression. The focused source-ASAN style-table case
passes in 3.62 seconds; external dependencies are uninstrumented. Native and
installed fltk-utils fixtures each pass 1/1, reopening isolated preferences,
clamping invalid geometry and retaining normal width through native maximization.
The independent dock fixture compares child-only/full native pixels. Window UI
preferences are separate from SQLite; synthetic app runs do not read normal UI
preferences. No document/checkpoint/engine change is introduced.

Full app ASAN was not repeated for this increment; the new focused fixture is the
memory qualification above. Hardware monitor hotplug/replacement, non-Windows,
accessibility and Word parity remain unqualified. Existing unrelated intermittent
paragraph observation stays recorded. See
[ADR-057](../../fltk-writer/docs/adr/057-style-table-and-window-utilities.md).

## Book character typography (2026-12-02)

Windows/MSVC Release source and installed host suites pass 22/22 each; core-only
model 10/10; pinned-font layout/PDF 11/11; installed native viewport 4/4. Engine
core/full and installed core-only consumer against the full SDK pass 1/1 each.
The installed consumer compiles/stores all five new properties against SDK 0.6.

New cases cover inherited/explicit-zero and mixed values, pending typing without
revision, combining UTF-8/RTL clusters, exact Undo/Redo, invalid atomic rejection,
kerning off/threshold equality, scale-dependent wrap and ambiguous visual carets.
The two-window native input test verifies local typing state and exact undo.
Actual Font/Advanced controls apply all five properties; light/dark Cancel retains
the snapshot. Captured pages were inspected. Native source/installed style-pane
interaction regressions at four DPI scales remain in their suites.

Independent PDF checks find 80%/125% matrices, embedded fonts and original
combining text through Poppler. Production-vs-Poppler raster mean RGB difference is
0.905/255 at 96 DPI, with ink bounds within two pixels. v7 bytes, explicit optional
defaults and isolated background SQLite close/reopen pass; exact legacy v1-v6 and
the frozen pre-extraction fixture remain qualified. No user stores/clipboard were
used. New Word typography capture is pending: an existing WINWORD instance was
present and was neither attached to nor closed. The older Word baseline still
passes; it does not prove new typography parity. Complex-script spacing policy,
cross-paint kerning, OpenType, non-Windows/accessibility/throughput remain open.

Source application and local component AddressSanitizer native smoke passes in
99.0 seconds, including the Advanced controls and existing style/table workflows.
External FLTK/font/render libraries are not ASAN-instrumented; this is a synthetic
Windows interaction check, not a complete memory-safety or performance guarantee.

## Shared Paragraph composition and fixture isolation (2026-12-02)

The source and installed host suites pass 22/22 each after the Paragraph changes;
the core-only model suite passes 10/10. Direct and style editors share grouped
alignment/indents/spacing/page-break controls, canonical preview and nested Tabs.
Native probes verify point values, first-line/hanging mapping, explicit tabs/break,
child/parent Cancel, accepted changes and Undo in light/dark themes. Headless tests
cover independent mixed flags/lists, explicit false/empty, exact Undo and atomic
rejection of unsupported cell page breaks. SQLite/checkpoint format is unchanged.

Repeated native runs exposed interference before the new Paragraph workflow:
FLTK on Windows synthesizes an outside menu click from WM_KILLFOCUS. Queued desktop
input could also reach the synthetic document. NativeEvents now isolates only the
fixture process's input, with explicit dispatch authorization consumed before
nested popup loops. Normal application startup is unchanged. The style test injects
the raw remote outside click in every menu and checks that only its explicit
Enter/Escape decides. Paint/focus/size messages still run; physical keyboard/IME,
native focus-loss dismissal and accessibility require separate platform tests.

The actual app smoke and style-pane tests at 100/125/150/200 percent pass five times
each (25 executions, 103.1 seconds), including strict partial/full pixels, resize,
float/redock and bounded previews. Native host tests are explicitly RUN_SERIAL.
Initial failing runs remain recorded under the ignored extraction logs; they are
not counted as qualification. The new Word reference captures remain pending.

Final source/local-component ASAN native smoke passes in 64.3 seconds with the
fixture boundary, including the shared Paragraph/Tabs paths. External static
dependencies remain uninstrumented. Final direct/style Paragraph captures in both
themes were inspected. The Word screenshots supplied afterward define the next
two-tab/units/line-spacing/flow increment, not a completed parity result.

## Canonical line spacing and source boundaries (2026-12-02)

Windows/MSVC Release source and installed host suites pass 23/23 each. Standalone
core-only model tests pass 11/11; pinned-font layout/PDF tests pass 13/13; installed
native viewport tests pass 4/4. Engine core/full/installed-core consumers pass 1/1
each. fltk-utils source and installed consumers pass 2/2 each, including optional
numbers, invalid edits and unedited numeric precision. Ordinary builds use local
dependencies and no user recovery/patient/key files or OS clipboard were used.

Native Paragraph probes cover all six choices, centimeter/comma input, nested Tabs,
mixed/inherited controls, private Cancel/OK and Undo. UI/recovery probe bodies now
compile from tests/ over the private Application ownership declaration; normal
startup does not install their input boundary. Source file separation is not a
physical-input or lean-binary qualification.

Independent Poppler word positions measure baseline distances of 13.798824,
20.698248, 27.597660, 24, 8 and 17.248536 points for the pinned 12-point six-case
fixture. Mean RGB errors versus production rasters range from 0 to 0.0385/255,
including tight exact clipping. The native clipping-only case keeps identical
line/glyph geometry while updating shadow pixels and restoring them on Undo.
Table row heights, body page-count changes, selections/hits, inherited/explicit
single spacing, split/history, v8 exact bytes/SQLite reopen and exact v1-v7 legacy
encoding are qualified. New Word capture, complete text-flow rules, advanced
OpenType/DOCX, large-book throughput, accessibility and non-Windows remain open.

Final source/local-component ASAN application smoke passes in 120.7 seconds,
including all six native spacing choices and Double-to-Multiple amount continuity.
External FLTK/font/render libraries remain uninstrumented. The final preset-sync
change also passes focused source and installed real-application smoke checks.

A fresh installed-SDK Release configuration with TYPELIOR_NATIVE_TESTS=OFF and
TYPELIOR_MODEL_TESTS=OFF configures/builds successfully after the source separation.
That production-option executable was not launched against user data. Final
light/dark Paragraph and Text flow captures were inspected; the latter currently
exposes only the implemented page-break control.

## Compact formatting and Dutch chrome (2026-12-02)

Source and installed Windows/MSVC Release application suites pass 23/23 each.
The final key-aware authored-style caption change additionally passes actual
application smoke and all four 100/125/150/200% style-pane native scenarios in
both builds (5/5 each). Final Dutch Font/Advanced and Paragraph/Text flow client
captures were inspected in both palettes. Accented UTF-8 messages are asserted.

Tests verify neutral inactive tab pages, compact dialog bounds, translated Cancel,
unsupported-language fallback and unchanged authored snapshot/layout/selection.
Native fltk-css 0.1.4 source contracts pass 3/3 and its independent installed
consumer passes 1/1, including tab pages and browser text. Per-source designs and
local documentation links were checked. No user preferences/recovery/clipboard,
patient data or keys were read or changed.

This delivery changes no engine schema/payload. A complete multi-DPI property
dialog/accessibility/Word comparison remains open in [formatting chapter](ROADMAP.md#formatting-formatting-dialogs-delivery-plan). Existing
engine geometry and previous ASAN evidence remain separate; this cosmetic/catalog
increment did not rerun ASAN or attempt a new Word capture.

## Paragraph pagination (2026-12-03)

Windows/MSVC source and installed SDK 0.8 application builds succeed. The source
application suite's first 24-case run passed 23 and exposed a new fixture's
incorrect assumption that Undo restores the revision number. Undo/Redo correctly
publish new revisions; the fixture now normalizes only revision metadata when
comparing exact authored payloads. Recovery, actual application/recovery and the
final captured application smoke pass after correction. The installed application
suite passes all 24/24. No real user workspace, recovery store, clipboard, patient
data or credentials are used by these tests.

The full installed-engine layout/renderer suite passes 14/14 after the pagination
increment; the added independent pagination-PDF check and its layout prerequisite
pass 2/2 (15 unique cases total). Tests include two-line widows/orphans, keep chains,
keep-lines, oversized/tiny-page fallback, explicit breaks, paragraph/table boundary
and caret/selection. The PDF verifier checks page/line counts, physical page boxes
and embedded Unicode fonts. This is not a new Word baseline. SDK core and its
installed core-only consumer each pass 1/1. Native source English/Dutch Text flow
captures were inspected; all four actual controls are present in compact pages.

Source binary: build/Release/pagination-review/typelior.exe. Installed-SDK binary:
build/installed-font-tab/pagination-review/typelior.exe. Captures:
build/pagination-captures/proof.png.*paragraph*.png. Source adapter packages use
fltk-dock 0.3.0 consistently with installed discovery.

Conditional payload v9 preserves explicit false and inherited/resolved flags,
SQLite reopening, reversible authored state, truncation rejection and exact
legacy-only v1-v8 byte profiles. Older apps reject new unsupported payloads.
Full Word pagination/DOCX parity, table-row splitting, accessibility and large-book
incremental/performance gates remain open; see [formatting chapter](ROADMAP.md#formatting-formatting-dialogs-delivery-plan).

## Captured paragraph pagination against Word (2026-12-03)

The isolated bounded pywin32 campaign completed all seven new DOCX/PDF cases with
Word 16.0 build 16.0.20625. Source hashes stayed unchanged, actual paragraph
controls/15pt exact spacing and saved DOCX text/page-break properties verified,
and all fifteen pages have the same normalized text distribution as production
engine PDF output. Paired Poppler raster pages were visually inspected. Glyph
boxes differ slightly (about 1.01pt in first-line yMin and 0.079pt in word width
in the first widow case); this is page-boundary qualification, not glyph/raster
parity or full DOCX roundtrip. Exact observations/limits are in the reference README.

The original six fixture hashes still pass their offline baseline after optional
case-list support. The disposable-child stale/non-Word process guard passes;
Word was not already open, no user Word instance was reused and the owned Word
closed normally. The new strict live verifier passes seven comparisons, and
the three pagination layout/PDF/offline-baseline CTests pass 3/3. Normal tests
require no Word instance, pywin32 or commercial runtime dependency.

## Ribbon refresh and table band editing (2026-12-03)

Source Windows Release suite passes 25/25, including new headless band-removal
scenarios and expanded native application/recovery checks. The final fitted-name
preview has a separate successful synthetic capture run with actual RGB/color,
inheritance, cache-during-typing, Undo/Redo, narrow-name and tile-resize assertions.
Source native style-table DPI cases and recovery are rerun after the preview-only
refinement. The core-only installed SDK consumer passes 1/1 against SDK 0.8.1.

The native smoke invokes real ribbon row/column deletion callbacks, checks reduced
cell geometry and exact caret/geometry restoration on Undo, and rejects a read-only
view command without mutation. Headless tests cover first/middle/last rows and
columns, two independently mapped view selections, surviving IDs/text, nested
attachments/linked frames/images, external REF invalidation, retained snapshots,
compound rollback, last-band parent exits and checkpoint import. SQLite flush/reopen
preserves deletion and Undo/Redo with unchanged payload version/schema; exact
historical v1-v9 codec checks remain in the suite.

Captures: build/table-editing-captures/proof.png.styles-popup.png and
proof.png.table-tools.png (plus existing light/dark/dialog cases). The popup now
shows styled names on one line. Actual colors/families/effects use the same canonical
renderer as the styles table. Long names fit down; tile previews are illustrative,
not calibrated point-size comparisons. Gallery-specific full DPI/accessibility,
physical-input qualification and large style/document performance remain open.

Source test binary: build/Release/table-editing/typelior.exe. Installed-SDK binary:
build/installed-font-tab/table-editing/typelior.exe. Table widths/dragging, rich
selections, merged cells, row splitting and full Word/DOCX parity are not delivered
by this increment; see [table chapter](ROADMAP.md#tables-table-editing-plan). Windows-only evidence is recorded here.

Installed-SDK Windows Release suite also passes 25/25 with fltk-writer 0.1.1 and
Turjan SDK 0.8.1. Final source affected checks pass 5/5 plus the full synthetic
capture exit 0. The final incremental build logs contain no compiler warnings.
The earlier full source build retains the pre-existing MSB8028 intermediate-folder
warnings; no new C++ diagnostics remain in the final increment.

## Preferred table columns and native drag (2026-12-04)

Windows source Release app suite passes 26/26, including the new core width model,
actual canvas separator events at 75/100/150% zoom, automatic reset, selection/history,
Escape, stale revision with/without an explicit refresh, and read-only rejection.
After hover-path refinement the explicit full synthetic capture exits 0; actual
column-guide.png and column-resized.png are retained under build/table-widths-captures.
The guide-only intermediate state publishes no snapshot or document reflow.

The rebuilt SDK 0.9 layout/PDF suite passes 16/16, including existing Word pagination
baseline, bidi and typography. Unequal 1560/4680 outer columns and fitted 600/1800
nested preferences retain common hit/cell geometry. Nested minima and Undo are
asserted. Independent Poppler/PDF proof checks all six additional physical cell
border regions. build/layout/tables/widths.png and the guide capture were inspected.
This adds no new Word table equivalence baseline.

Installed core-only SDK consumer passes 1/1 against SDK 0.9.0. Recovery tests retain
exact historical fixture hashes/v1-v9 re-encoding; custom widths roundtrip as v10,
including SQLite flush/reopen, Undo/Redo, truncation and invalid padding-only widths.
The SQLite schema remains unchanged; old applications reject unsupported v10.

Source binary: build/Release/table-widths/typelior.exe. Installed binary:
build/installed-font-tab/table-widths/typelior.exe (fltk-writer 0.1.2/SDK 0.9.0).
Row/whole-table resizing, exact numeric properties/distribution, spans/merge/split,
cell styling/borders/shading, repeating headers, split rows, floating wrap, captions,
full DOCX/Word parity, large-table performance and physical-input/accessibility
qualification remain open in [table chapter](ROADMAP.md#tables-table-editing-plan). Zoom tests are not a full DPI
matrix. Hover is limited to current-page cells; no latency target is claimed.

An initial installed 200% style-pane comparison reported a difference. Its captured
2000x1600 client extended offscreen and contained clipped/black Windows DC regions.
The diagnostic fixture now fits all requested native client rectangles within
logical monitor work areas (including floating/moved windows). Strict pixel equality
and the original interaction assertions are retained. The corrected 200% source
case passes five consecutive runs and source app/100/125/150 checks pass 4/4. This
improves capture validity; the original single mismatch alone does not establish a
production table/style-rendering defect or prove its unique cause.

The rebuilt viewport repaint test initially classified eight isolated red LCD
fringe pixels as stale authored ink (each adjacent to paper and black; no remaining
authored color/highlight). Its large-glyph probe now counts 2x2 authored-color areas
and independently asserts cleared canonical values. Positive color/highlight and
strict zero-after-clear assertions remain; partial/full pixel comparison is not
relaxed. Diagnostic image: build/viewport/selection-cleared.png.

Final Windows installed-SDK application suite passes 26/26, including the corrected
visible-work-area 200% test. The rebuilt viewport suite passes 4/4 after LCD-aware
color probing; layout/PDF remains 16/16 and the core SDK consumer 1/1. Final source
affected app/style cases also pass, with five consecutive strict 200% comparisons.
No non-Windows, complete Word-table parity or large-table latency claim is made.

## Structural selection and property qualification (2026-12-04)

Windows source and installed-writer application suites pass 27/27 each with
fltk-writer 0.1.3/Turjan SDK 0.10. Installed core-only consumer passes 1/1;
rebuilt layout/PDF suite passes 16/16 and viewport/edit/repaint/PDF passes 4/4.
Final menu-theme/numeric-display refinement also passes each affected native
application smoke case. Build logs retain MSB8028 warnings in reused source build
intermediate directories; no compiler diagnostics for these changes were observed.

New core coverage checks reverse rectangles, TSV, independent editors, recursive
formatting, clear-versus-structure deletion, selected bands, nested attachment
cleanup, snapshot retention and history. v11 recovery checks exact metadata,
SQLite flush/reopen, Undo and truncated input. Existing historical byte profiles
and fixture checks remain. Layout adds precise left/center/right narrow origins.

The native smoke drives ribbon selection, actual left/top/corner gutter events,
right-click/Menu callbacks, real context Cancel and actual modal property OK/Cancel.
The width/metadata change is one Undo. Test-owned captures live under
build/table-selection-captures/proof.png.*: structural selection, context popup
and all three properties pages. No user windows, DB/recovery or OS clipboard are
used. Numeric display uses centimetres while canonical storage remains twips.

The usable binary is build/Release/table-selection/typelior.exe; installed-package
proof is build/installed-font-tab/table-selection/typelior.exe. Full spans/merge/split,
Row/Cell pages, headers/row splitting, borders/shading, floating wrap, captions,
DOCX/Word table parity, accessibility and performance remain open. Native event
injection/captures do not replace full physical-input/DPI/platform qualification.

## Shared themes and table popup placement (2026-12-04)

The host previously loaded its own complete CSS, omitting the library's standard
menu metrics. It also added the window/root offset to Fl_Menu_Item::popup inputs,
which FLTK converts itself. Typelior now consumes the full fltk-css target and
shared Office/dark themes directly. Ribbon/property roles belong to fltk-css
0.3.3; local CSS files and template generation are removed. Distribution's missing
Dutch caption is supplied. Canonical document/persistence formats are unchanged.

Windows source suite passes 27/27. The native table fixture asserts both mouse
and keyboard popup anchors from a nonzero test-window origin, shared 10px row/8px
item metrics, Dutch text and Cancel in both palettes. Palette tests now expect
the shared Office/dark selection accents; old app-only expected colors were
removed. Existing style-pane 100/125/150/200% checks retain strict repaint equality.
Library standard-role/native tests and its installed consumer qualify CSS reuse.
Physical multi-monitor/DPI and complete Word-level table editing remain separate
open work. Captures are test-owned and use no real clipboard or recovery store.

Final installed-writer qualification also covers all 27 cases: the nine native/
reference cases passed first, then the remaining 18 passed after relinking all
test targets into the new menu-consistency output directory. Initial missing
executables were Not Run, not passing results. Source suite is 27/27, fltk-css
style/checkbox/native suite 3/3 and its isolated installed consumer 1/1.

Actual Dutch light/dark mouse/keyboard menu captures under
build/menu-consistency-captures/proof.png.table-context-*.png were inspected.
Menu placement assertions pass for all four cases. Binary:
build/Release/menu-consistency/typelior.exe; installed-writer build:
build/installed-font-tab/menu-consistency/typelior.exe.

## Table milestone B.1: logical addressing (2026-12-04)

Turjan SDK 0.10.1 adds table_cell_at/table_cell_address and centralizes current
rectangular addressing in selection/extraction, band edits and layout. Shape,
zero dimensions, multiplication overflow, outside coordinates, foreign owners,
roundtrip and unchanged-snapshot assertions pass in the augmented selection
fixture. Five affected model/recovery cases pass; installed core consumer passes
1/1 against the rebuilt SDK. No public existing value layout or payload changes.

This completes only the first B.1 checklist item. No merged-cell topology, merge/
split command, new Word reference result or performance gain is claimed. The plan
now tracks six ordered milestones with implementation and evidence gates.

Final regression evidence: the remaining 22 source cases pass after the five
affected cases above (all 27 source cases covered). Installed-SDK layout/PDF suite
passes 16/16 and core-only consumer 1/1. Binary is
build/Release/table-grid/typelior.exe. These Windows checks preserve existing
rectangular behavior; they do not establish merged-cell or complete Word parity.

## B.1 span/merge/split qualification (2026-12-04)

Windows source suite passes 28/28, covering ownership/coverage, split/refinement,
crossing band edits, nested content/attachments/references and snapshot history.
The deterministic 120-operation mixed campaign requires actual mutations and exact
Undo/Redo. Navigation includes Tab skipping covered coordinates, leading-nested-
block caret resolution and cell/table Select All progression. Native tests exercise
Merge/Split modal OK/Cancel, readonly and column dragging beneath spanning owners,
including no drag-time publication and one reversible release edit.

Installed application suite passes 28/28; installed core consumer 1/1 against SDK
0.11; viewport/edit/repaint/PDF suite 4/4. The layout/PDF suite passes 17/17 with
independent absent-internal-edge checks and the offline Word baseline. Earlier
v1-v11 profile/hash checks remain; conditional v12 verifies exact encode/decode,
SQLite reopening, split Undo and malformed/truncated span rejection.

An isolated bounded Word capture actually opened, resaved and exported the generated
synthetic merged DOCX with Word 16.0.20625. The checked-in baseline pins source/PDF
hashes and checks six unique owners, retained labels and a 3000-twip merged width
against current output. This does not establish full Word glyph/row-height/pagination
or general DOCX roundtrip parity. The synthetic ZIP generator is test tooling;
application document import/export is separate. No user documents/macros/recent
entries were used.

The actual merged selection was inspected in
build/table-spans-captures/proof.png.merged-table.png. Vertically connected spans
are indivisible page bands; taller-than-page bands reject under the existing
unsplit-row profile. B.2/table properties, page splitting/headers, custom borders/
shading, floating/captions, accessibility and performance remain open.

Source binary: build/Release/table-spans/typelior.exe. Installed-package proof:
build/installed-font-tab/table-spans/typelior.exe (writer 0.1.4, SDK 0.11).

The final installed suite remains 28/28 after the navigation checks; the rebuilt
viewport suite remains 4/4. The installed core export consumer is 1/1 against the
final archive. See [model design](../tests/model/table_merge.cpp.design.md),
[native interaction design](../tests/ui/table_selection.cpp.design.md) and
[Word baseline scope](../tests/reference/baselines/word-table-spans-16.0.20625.json.design.md).

## B.2 completed (2026-12-04)

SDK 0.11.1/writer 0.1.5: source suite 29/29 and installed application suite 29/29;
layout/PDF 18/18 including offline Word B.2 reference; viewport/edit/repaint/PDF
4/4; installed core consumer 1/1. Logs: build/table-topology-final-source-tests.log,
build/table-topology-final-installed-tests.log,
build/table-topology-final-layout-tests.log and
build/table-topology-final-viewport-tests.log. Source/installed builds and tests
are distinct; installed qualification reinstalled the complete bundled SDK so no
older headers shadow current public methods.

The core table_topology.cpp covers spans, unequal widths, all current properties,
reference identities, independent grid/text endpoints, cross-table inactive scope,
separator late/existing carets, exact Undo/Redo, incompatible/text/referenced/field
gaps, row limit, nested/direct neighbors and owned images. Deterministic campaigns
exercise 240 mixed operations plus 40 nested split/join cycles. Native tests repeat
six body and three nested cycles through real commands in two views, including
readonly guards, current geometry and subsequent bands. Recovery reopens split,
joined and undone topology through the unchanged SQLite schema/conditional v12.

The optional isolated Word runner actually applies Table.Split and separator-only
Range.Delete to synthetic horizontal-span documents, saves copies and exports PDFs.
The checked-in baseline pins source/PDF hashes for Word 16.0.20625, empty separator,
row counts, seven content owners and physical cell widths. Word normalizes an
unused grid boundary after split; the engine retains logical columns and explicit
spans. The geometry/content comparison records that difference. Word COM rejected
the earlier vertical-span input without splitting; that is not passed evidence.
Engine tests independently cover clean splits around vertical spans. General DOCX,
pixel/row-height/pagination parity, physical input/DPI/platform/accessibility and
large-document performance remain unqualified.

An actual captured Table tools ribbon was visually inspected at
build/table-topology-captures/proof.png.table-tools.png. The Structure actions fit;
existing ribbon horizontal overflow remains when all table groups exceed width.
Testable source binary: build/Release/table-spans/typelior.exe. Installed-package
proof: build/installed-font-tab/table-spans/typelior.exe. Row/cell properties and
later table milestones remain tracked in [table chapter](ROADMAP.md#tables-table-editing-plan).

## Compact table ribbon (2026-12-04)

The source native smoke passes with final optional captures; the installed-package
native application smoke passes 1/1 after rebuilding the application. This retains
actual table insertion/deletion/merge/split/properties, shared-window history and
selection regression. The selection dropdown invokes its four real native item
callbacks and verifies cell/row/column/table scope without changing the document.
Logs: build/table-ribbon-final-native.log and build/table-ribbon-installed-native.log.

Visually inspected English and Dutch Table tools, Dutch dark mode and a 600px
compact layout. Final captures live in build/table-ribbon-captures/final.png.*;
table-tools-nl.png shows all five groups without a ribbon scrollbar at 1100px.
Existing shared compact panels keep commands reachable at 600px. Twelve additional
pinned Fluent SVGs extend the existing subset to 36; all local hashes match the
manifest, with original MIT attribution retained. Ordinary builds stay offline.

This change composes existing ribbon/toolbar/CSS components; no generic API, engine,
persistence or application-specific theme rule changes. Later row/cell properties,
borders/shading/headers and full physical input/DPI/platform qualification remain
open. Prior B.2 model/layout/PDF qualification remains the relevant engine boundary;
it was not claimed to be a new complete Word-parity qualification here.

## Word-reference table interface (2026-12-04)

Final source native smoke passes with captures; the application smoke against
installed writer/ribbon packages passes 1/1. Logs:
build/word-table-ribbon-verified-native.log and
build/word-table-ribbon-installed-native.log. Real popup opening/Escape proves
Select/Delete does not apply an implicit action; actual deletion items retain
row/column/table Undo checks. Nested/shared-window joins use the arrow item and
remain accessible beside a disabled first-row split.

fltk-ribbon 0.4.1 source and installed-consumer contracts each pass 1/1. They verify
that Alt+Down cannot enter a disabled menu and that disabling only its primary
action does not disable a still-valid menu. Typelior's installed proof explicitly
uses the installed 0.4.1 ribbon archive, not the source target.

All 49 manifest SVGs pass SHA256/XML checks: 36 unchanged pinned Fluent sources
and 13 original MIT table command drawings. Adjacent SVG designs and LOCAL-LICENSE
record the local artwork. Final reference captures are in
build/word-table-ribbon-captures/verified.png.*. English/Dutch, dark and narrow
variants were visually inspected; small commands align left and the selection
arrow stays beside its caption. The physical geometry/hierarchy is closer to the
provided Word reference; missing engine-backed dimensions/alignment/margins/data
remain later milestones. No full Word parity or physical DPI/platform matrix is
claimed. No engine/schema/document font behavior changes.

## Vertical cell alignment: 2026-12-04

Synthetic SDK 0.12/writer 0.1.6 cases cover uniform/mixed scope, no-op/invalid
rollback, independent editors, nested cell independence, span-combined height,
split/band inheritance, merge survivor and table split/join. Conditional v13 is
roundtripped through isolated SQLite reopening with Undo and older byte profiles.
Common geometry checks preserve borders while moving lines, selection/hit and
nested rectangles; independent PDF extraction verifies baseline order/midpoint.

The source application suite passes **30/30**, installed SDK core **1/1**,
layout/PDF **18/18** and viewport/edit/repaint/PDF **4/4**. Actual owned-window
captures show the bottom-aligned text, translated light/dark table ribbon and Cell
property page. A visual defect in selected native radio feedback is repaired in
shared fltk-css 0.3.4, with checked-state contract checks for all four themes.
The installed-writer/SDK application suite also passes **30/30**. The final source
smoke/capture passes after the shared CSS correction, as do fltk-css native/theme
contracts **3/3** and its installed-header consumer **1/1**.

These are Windows synthetic/model/native/PDF checks. Existing Word baselines
continue passing; no new Word vertical-alignment parity or full physical-input,
DPI/platform/large-table-performance claim is made. Row heights, margins and
text direction remain open in milestone C.

## Logical row heights: 2026-12-04

SDK 0.13/writer 0.1.7 synthetic cases cover auto/minimum/exact values, validation,
mixed/shared editor state, no-op/reset/history, structural inheritance and v14
SQLite reopening. Nested clipping keeps retained text/borders, hit/selection/caret
and damage geometry inside exact ancestors. Independent Poppler/Pillow PDF and
direct-raster checks verify that no nested ink leaks under an exact row.
The layout/PDF suite passes **20/20**, including existing Word baselines, and the
installed SDK core consumer passes **1/1**. Native tests include Row/Cell/table
one-Undo drafts, exact geometry, readonly, hidden-caret keyboard context and mixed
plain-OK versus explicit scope. The enlarged sustained native smoke has a bounded
45-second timeout; the old 20-second limit expired despite an isolated successful
full run. Ordinary enabled inputs reapply the shared stylesheet after activation.

The observed source render/captures use only synthetic documents and explicit
artifact paths. A live Word reference was not run while another Word session was
open. Exact here measures the complete outer rectangle, with no claim of Word's
historical extra bottom padding, full DOCX parity, row drag/splitting, physical DPI
or other-platform/performance qualification. See ADR 074 and the table plan.

Final C.2 qualification: source and installed application **31/31** each,
layout/PDF **20/20**, viewport/edit/repaint/PDF **4/4**, and installed standalone
core SDK consumer **1/1**. The final native smoke also asserts enabled input
colors after changing Auto to Minimum and passes mixed-row draft/scope workflows.
Owned captures are in `build/row-height-captures`; all inputs are synthetic.


## Table sizing/appearance qualification (2026-12-05)

SDK 0.14 / writer 0.1.8: source and independently installed application suites
**32/32** each, layout/PDF **21/21**, viewport/edit/repaint/PDF **4/4**, and installed
standalone core consumer **1/1**. Artifacts/logs use the `table-completion-*` prefix.
The 1024-cell/four-page scale fixture observed median full layout 115.1 ms, 24 shared
editor/history property edits 61.9 ms and 800x600 RGB tile 18.1 ms / 1,440,000 bytes.
This is one local bounded measurement, not a platform/document-size guarantee.

New native cases exercise row/corner and nested separator release-only gestures,
Escape/Undo, distribution/content/window fitting, private appearance preview/OK/
Cancel/readonly, and cell/preset/border persistence. Shared grid segments paint once;
independent Poppler/Pillow checks verify fills and patterns in PDF and direct raster.
Partial/full pixel checks include a border-only update with unchanged cell boxes.
They caught an untracked corner handle; its old/new rectangles now participate in
transient overlay damage. A command-routing regression was also fixed before the
passing full run. The system-font campaign now needs 38.5 seconds in isolation;
its former 30-second timeout was raised to a bounded 60 seconds. Source application
smoke remains bounded to 45 seconds. Tests require a Windows display and run serially.

No patient data, user recovery store, native clipboard 1 or existing Word session
was used. Current new-property/zoom/native-window tests are not full physical/DPI
qualification or new Word/DOCX parity evidence. Cell text orientation and the broad
professional-flow gates remain open in [table chapter](ROADMAP.md#tables-table-editing-plan). Five preset header
flags affect appearance; repeating-page headers are separate future behavior.


## Cell text orientation qualification (2026-12-05)

SDK 0.15 / writer 0.1.9: source and independently installed application suites
**32/32** each, layout/PDF **23/23**, viewport/edit/repaint/PDF **4/4**, standalone
installed core consumer **1/1**. Logs/artifacts use `cell-direction-*`; optional
native captures are in `build/cell-direction-captures`.

Both quarter-turn directions retain searchable PDF text, independent nested grids,
logical UTF-8 positions and one-step history. Tests cover inverse hit/caret/selection,
exact row/side clipping, physical-axis fitting, themed selected pixels, partial/full
repaint, private modal drafts and both along/across native arrow directions.
Centered multiline text exposed a glyph-only hit band and alignment-inflated natural
advance. Input now considers the full inline band, and measurement ignores alignment
placement. Across-axis movement retains the preferred physical inline coordinate;
it need not land on the first byte of a differently centered target column.

Conditional v17 reopening/Undo and malformed enum/count/duplicate-ID/truncated tails
are checked beside exact historical v1-v16 profiles. No user documents/recovery/
clipboard 1 or existing Word session participates. This is native quarter-turn text,
not full OOXML/East Asian vertical shaping, production DPI/physical-input qualification
or new Word/DOCX parity evidence. Broader row flow gates remain in the table plan.

## Repeated header qualification (2026-12-05)

SDK 0.16 / writer 0.1.10. Full source and independently installed application
suites passed **33/33 each** (`build/Release/header-tests.log` and
`build/installed-font-tab/header-tests.log`). The later keep-with-next reservation
and ordinary-caret lookup changes were rebuilt in source/installed consumers and
qualified with focused application smoke tests in both configurations and the
native viewport suite. Final focused logs use `header-qualified-*`.

Final layout/PDF suite passed **25/25** (`build/layout/header-flow-tests.log`),
viewport/edit/repaint/PDF **5/5** (`build/viewport/header-qualified-tests.log`),
and installed standalone core **1/1**. The new native case performs six edits/Undo
cycles from a continuation header in two real shared views; source text changes
once, all page copies update and scroll stays on the clicked occurrence. Readonly
rejects mutation. Header and height ribbon actions open the Row page; Cancel is
a no-op and accepted count/other properties undo together.

Headless cases cover prefix bounds and merged boundaries, insertion/deletion,
refinement, split/join/history, all-header placement, orphan/impossible-fit guards,
keep-with-next introductions, rotated/merged/nested contents, source IDs, inverse
hits, selection and nonduplicated continuation borders. pypdf and Poppler/Pillow
independently confirm identical searchable two-row headers on three pages and
exactly one copy of each data row. PDF/direct raster strips and native Row/shared
view captures were inspected. Artifacts: `build/layout/table-headers`,
`build/viewport/table-headers`, `build/header-captures`.

Conditional v18 encoding/reopening/Undo and malformed header count/ID/truncation
checks pass alongside exact historical default profiles; SQLite schema is unchanged.
The existing 1024-cell/four-page probe recorded a 53.34 ms median layout and
35.83 ms for its 24 model edits on this shared Windows machine. This is measured
fixture evidence, not a sustained editing latency or general performance guarantee.
No live Word comparison, user documents/recovery, native clipboard 1 or physical
input/DPI qualification was performed. Split-row/floating/professional-flow gates
remain open; text-to-table remains planned, not implemented.

## Whole-table flow and discoverable controls (2026-12-05)

Versions: Turjan 0.17.0, writer 0.1.11, utils 0.2.0, toolbar 0.2.0, CSS 0.3.5.
Source/installed Typelior suites passed **33/33 each**. Final source full run is
`build/Release/table-final-tests.log`; installed full run is
`build/installed-font-tab/table-qualified-tests.log`, followed by the focused
menubar-state smoke in `table-menu-final-smoke.log`. Two final Dutch preflight
message additions were rebuilt after those runs; no behavior/API changed there.
Layout/PDF **25/25** (`build/layout/table-flow-tests.log`), viewport **5/5**
(`build/viewport/table-flow-tests.log`), installed core **1/1**. All GUI campaigns
run serially on Windows and use synthetic, test-owned content/windows only.

Utils source **6/6**, including light/dark size-picker tests at 100/125/150/200%
FLTK scale; installed consumers **3/3**. Toolbar source/installed **2/2 each**,
with real native menu popups, custom/CSS-compatible label ownership, disabled/check/
shortcut metadata and cancellation. CSS source **3/3**, installed consumer **1/1**;
CSS-wrapped checkboxes retain the native indicator/no outer button frame.

Native Typelior tests cover grid hover/Cancel, 3x2 commit, numeric 17x2 beyond the
visible grid, private width rejection, readonly, one Undo, preset/flag controls,
two contextual page availability and root/ribbon/context deletion scope. Full
capture smoke passed in `build/table-interface-captures/qualified.log`; light/dark
picker and context captures plus the design ribbon were visually inspected.
The menu image adapter resolves final item indices by command ID, since inserting
into earlier submenus moves later positions. The selection test restores its entry
ribbon page so later narrow-Home captures target the correct page.

Keep-together tests cover ordinary pagination between intact row bands versus moving a
whole fitting table, oversized table fallback with repeated headers, preceding
keep-with-next, no-op/Undo, inherited split/join properties, and conditional v19
codec/reopen/Undo/malformed counts, IDs, bool and truncation. Independent PDF
extraction verifies all kept row labels on page two and searchable headers across
an oversized table. Older default checkpoint byte profiles and SQLite schema
remain unchanged. No fresh live Word/DOCX comparison was performed.

The 1024-cell/four-page fixture recorded a 114.13 ms median layout and 69.41 ms for
its 24 model edits under a shared/concurrently compiling Windows run. This does
not establish latency, memory, OS input or long-duration performance guarantees.
The broad original 1.2/1.3 and 2.2 gates remain open. Row continuation fragments,
full nested keyboard range extension, floating toolbar, live Row/Cell draft preview,
additional units and complete accessibility are not delivered by this increment.
Text-to-table conversion remains planned, not implemented. No user recovery,
patient data, keys, clipboard 1 or existing Word session was accessed.

## Simple row continuation qualification (2026-12-05)

Versions: engine SDK 0.18.0, writer 0.1.12. Utils, toolbar, ribbon and CSS are
unchanged by this increment. Builds use the existing Windows VS2022 configurations
and explicit installed prefixes. No new dependency or network fetch is introduced.

| Qualification | Result | Evidence under Typelior build/ |
| --- | --- | --- |
| Source application/model/recovery | 33/33 | Release/row-fragments-final-tests.log |
| Installed application/model/recovery | 33/33 | installed-font-tab/row-fragments-tests.log |
| Layout/PDF/bidi/regressions | 27/27 | layout/row-fragments-tests.log |
| Final UTF-8/soft-wrap continuation + independent PDF | 2/2 | layout/row-fragments-final-tests.log |
| Native viewport/repaint/edit/header/fragment | 6/6 | viewport/row-fragments-tests.log |
| Final UTF-8-guarded two-view fragment case | 1/1 | viewport/row-fragments-final-tests.log |

Installed standalone core: **1/1** at engine
build/consumer-full-core/row-fragments-tests.log. Source/installed builds and writer
paged install were rebuilt for the changed public structures/ABI.

The synthetic layout fixture requires actual UTF-8 bytes for the accented character
before measuring. Independent pypdf extraction verifies all 31 source lines once,
short-cell text once, repeated headers and final tail text. Poppler/direct raster
checks bound ink to the page body. The owned PDF page and two-view screenshot
were visually inspected; no replacement question mark is accepted by the final
fixtures. A soft-wrapped, multi-page paragraph additionally checks contiguous
source byte coverage and progress when keep-lines cannot fit a fresh page.

The 1,031-line case spans 130 pages and recorded **553.51 ms** in one shared Windows
run. This qualifies bounded progress/conservation, not a latency or memory SLA.
Paragraph break bounds are cached once so testing each break does not rescan the
entire source paragraph. This is not a long-duration large-document campaign.

Native tests create two owned FLTK views, inject event fields, click a continuation
and run six insert/Undo cycles against one canonical paragraph, then reject a
readonly edit. They preserve byte offsets, source line counts and the visual page.
These are not real OS pointer/key, display-transition or accessibility tests.

The Row property acceptance/Cancel/readonly workflow authors permission together
with height, scope and other table values. Conditional v20 recovery tests include
mixed tables (one default, one with continuation), exact byte roundtrips,
malformed/truncated/count/ID/bool rejection, isolated reopen and Undo. Undo publishes
a new revision: assertions compare recovered source revision/properties/profile,
not the entire pre-Undo byte sequence. Older fixture bytes/schema remain unchanged.

Supported splitting is deliberately limited to top-aligned horizontal direct
paragraphs, automatic/minimum height and horizontal merges. Exact/header/nested/
vertical-span/rotated/center-bottom/keep-next bands stay intact or reject oversize.
Recursive pagination, professional keep-next flow, floating tables, live draft
preview and the broad physical multi-window/DPI campaign remain open. No new live
Word/DOCX reference was taken. Existing offline Word baselines remain regressions.
No patient data, user recovery, native clipboard or existing Word session was used.

Validated engine commit: 2086737; writer commit: fa5103a. Both are pushed to main.

## Cell paragraph link qualification (2026-12-05)

Engine patch 0.18.1, unchanged writer API/version 0.1.12; rebuilt source and
installed static packages. No new dependency, public structure/ABI, widget,
checkpoint version or SQLite schema. ParagraphLayout remains the authored source.

Final checks:

- Source full host **33/33**: build/Release/cell-keep-qualified-tests.log.
- Installed full host **33/33**:
  build/installed-font-tab/cell-keep-qualified-tests.log.
- Layout/PDF/bidi/old Word baselines **29/29**:
  build/layout/cell-keep-tests.log.
- Native viewport/repaint/edit/header/linked-row **6/6**:
  build/viewport/cell-keep-tests.log.
- Installed standalone core **1/1**: engine
  build/consumer-full-core/cell-keep-tests.log.

Fixed-metric tests distinguish linked/unlinked starts, multi-paragraph chains,
header reservation, a long paragraph's two-line tail and impossible links versus
feasible keep-lines/widows. A paragraph-gap case checks measured before/after
spacing is retained exactly once. Source line conservation, complete geometry,
source snapshots and Undo are checked. Independent pypdf extraction verifies the
resulting page assignments and searchable text. The owned linked-page PDF was
rendered with Poppler and visually inspected.

A 600-paragraph all-linked source made bounded progress through 76 synthetic
small pages; one layout run recorded 140.28 ms under concurrent compilation.
This is not a latency/memory SLA or long-duration campaign. Link barriers use a
linear difference-array pass rather than repeatedly scanning overlapping chains.

The native two-view case now has a linked long paragraph with a kept two-line
successor, exercising its same canonical source during six insert/Undo cycles.
It uses injected FLTK fields, not real OS events. The isolated mixed-table recovery
fixture now also asserts the cell link after reopen, preserving existing format.

New live Word comparison, recursive nested/vertical-span flow, rotated/center-
bottom continuation and the full physical/DPI stress campaign remain open. No
patient/user-recovery/clipboard/Word state is used by these tests.

### Aggregate smoke budget investigation

The first installed suite hit its former 60s system-font UI cap, and a repeat
campaign reproduced that cap. A diagnostic complete run took 59.3s. The next
bundled-font application smoke also exceeded its earlier 45s cap. These variants
execute the same expanded font/dialog/table/style campaign; the last visible
resize marker alone did not identify the slow portion.

Nested insert/push/drag/release/Undo/restore timing showed that campaign itself
finishing in roughly 1.2-2.2s. Smoke stages now report elapsed time. The resize
wait explicitly requires the current session result/source revision within its
existing five-second publication deadline. Unexpected command errors still throw
in synthetic mode rather than wait in a native alert. No assertions were removed.

Both full aggregate variants now have a consistent 90s test budget, separate from
per-operation deadlines. The instrumented system-font case passed three consecutive
bounded runs at **47.15s, 45.54s and 53.37s** in
build/installed-font-tab/cell-keep-system-font-final-campaign.log. Final complete
source and installed suites then passed 33/33 each. Their bundled/system UI cases
recorded **45.55s/37.12s** and **45.54s/47.24s**, respectively. These are qualification
measurements of many actions, not per-action production latency targets. Earlier
failure/diagnostic logs are retained under the same build directories.

Validated engine commit: ca02e27; writer documentation commit: 23e3006. Both are
pushed to main.

## Nested row-band qualification (2026-12-06)

SDK 0.18.2 continues opted-in top-aligned horizontal outer rows between intact
immediate-child row bands. Nested and outer header prefixes coexist; source
paragraph/story/table IDs, UTF-8 bytes and logical child heights are conserved.
Writer 0.1.12 reuses existing geometry/input paths. Checkpoint v20 is unchanged.

| Campaign | Result | Log relative to repository |
| --- | --- | --- |
| Source host | 33/33 | build/Release/nested-qualified-tests.log |
| Installed host | 33/33 | build/installed-font-tab/nested-qualified-tests.log |
| Layout/PDF | 31/31 | build/layout/nested-qualified-tests.log |
| Final nested sibling/output extension | 2/2 | build/layout/nested-final-tests.log |
| Installed native viewport | 7/7 | build/viewport/nested-qualified-tests.log |
| Installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/nested-qualified-tests.log |

The native nested test checks six child-data insert/Undo cycles in two views,
independent child column resizing at .75/1/1.5 zoom, repeated child-header editing
on page three, source publication and readonly rejection. The synthetic events
remain FLTK field injection, not physical mouse/DPI qualification.

The headless fixture checks both header levels, data ink exactly once, parent
blank-margin/short-sibling hits, innermost child hits, selection across repeated
headers and logical child sizes. A shorter second child table exhausts before its
peer and stops repeating headers. Atomic child vertical spans with rotated text
retain inverse-hit frames. A fitting kept child moves whole. Oversized child bands,
oversized child header prefixes and unsupported outer spans reject without edits.
Isolated recovery combines outer split permission with nested headers, exact child
heights, widths and text, verifying exact v20 bytes after reopen and atomic Undo.

pypdf independently checks searchable text/header counts. Rotated exact paragraphs
wrap identifiers; their canonical comparison removes layout whitespace. Poppler
and direct Cairo output agree on nested header color and blank margins. The owned
PDF page build/layout/nested-flow/pdf-page-1.png and native two-view capture
build/viewport/nested-flow/nested-flow-views.png were visually inspected.

An initial complex-hit assertion used an exact shared rotated-paragraph boundary;
it now targets inside the first caret. Initial native resize setup subtracted an
already-applied scroll position; the fixture now computes absolute scrolling from
scroll_y plus the page rectangle. A header length assertion was corrected to the
expected string's length. No production input assertion or deadline was removed.

Outer vertical spans, other outer alignment/direction continuations, recursive
splitting inside a child band, floating tables, live Word parity, real display/DPI
transitions and sustained multi-window performance remain open. No user/clinical,
clipboard, existing recovery or live Word state was touched.

Engine commit d026611 and writer documentation commit ea0037e are pushed to main.

After the Dutch accent repair, both hosts were rebuilt and the final application
smoke, system-font UI and recovery subset passed **3/3** in each mode:
build/Release/nested-final-ui-tests.log (35.39s) and
build/installed-font-tab/nested-final-ui-tests.log (37.98s). This final change is
translation-only; engine behavior is covered by the complete campaigns above.
The additional complex-page-1.png Poppler render was also inspected: merged child
borders, rotated paragraphs and the repeated child prefix remain inside the outer
continuation frame.

## Connected vertical-span qualification (2026-12-06)

SDK 0.18.3 continues top-aligned horizontal outer spans between whole logical data
rows. Every connected row must opt in and use flexible measured height that fits
fresh. Source row measurements remain authoritative despite physical last-row
fill/terminal growth. Writer 0.1.13 protects flowed row/corner handles and resolves
column widths from the visible logical row under a continued spanning owner.
The authored graph, public ABI and conditional v20 recovery remain unchanged.

The synthetic layout fixture covers eight connected rows with staggered owners,
per-row neighboring labels, source byte conservation, canonical row/rows flags,
original row measurement against a tall-page control, blank-owner hits, selection,
closed no-header continuation frames, and atomic nested rows/headers. Missing
permission, exact rows, unsupported alignment and individually oversized logical
rows reject without edits. Undo restores exact derived geometry.

A separate one-column fixture checks real first-prefix reservation for a fitting
kept paragraph after an introduction. Its introduction has explicit spacing so
there is insufficient partial-page room regardless of the font's line metrics.
The original header and paragraph must move together. Candidate pages may not
silently consume zero units from an unfinished active owner. Nonfinal pages fill
available space through their last flexible row, avoiding waste for nested units.

Native tests use two owned views, six UTF-8 insert/Undo cycles, column dragging at
.75/1/1.5 zoom, exact complete table-width conservation, a visible protected row
edge, repeated header editing and readonly rejection. The separator's exact bottom
edge is also checked at .75 zoom. An off-page owner-start row must never shrink
the computed table extent. The v20 isolated recovery fixture combines parent
vertical spans and both split permissions with nested headers, exact child heights,
widths and text; reopen and atomic Undo retain exact checkpoint bytes.

pypdf independently verifies main/peer/per-row/tail text once, repeated outer
headers and nested data once. Poppler and direct Cairo output retain blank page
margins. Owned artifacts build/layout/span-flow/pdf-page-1.png and
build/viewport/span-flow/span-flow-views.png were visually inspected.

The initial span planner left unused continuation space and rejected the nested
fixture. Nonfinal last-row fill fixes that without changing source heights. The
first kept-start test lacked enough introductory spacing to force a fresh page;
that fixture now states the condition explicitly. Failed/diagnostic logs remain
under the relevant build directories; no semantic assertion or deadline was removed.

These are Windows tests with injected FLTK fields and explicit synthetic paths.
They do not certify real OS/DPI transitions, sustained multi-window performance,
live Word parity, floating placement, other outer alignments/directions or splitting
an individually oversized logical row/child band inside a connected span.

Current completed runs:

| Campaign | Result | Log relative to repository |
| --- | --- | --- |
| Source host, including final prefix reservation | 33/33 | build/Release/span-final-tests.log |
| Final installed host | 33/33 | build/installed-font-tab/span-final-tests.log |
| Final layout/PDF | 33/33 | build/layout/span-final-tests.log |
| Final installed native viewport, including exact frame edge | 8/8 | build/viewport/span-edge-tests.log |
| Final installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/span-final-tests.log |

The source host was rebuilt after the final exact-edge hit adjustment. That input
path is qualified by the complete native viewport run above; the full installed
host campaign uses that same final package. The two-view native fixture uses one
owned window with two views, not two OS-level windows.

Engine commits d8f3837/82c43a6 and writer initial commit 8706133 are pushed to main;
the exact-edge follow-up and host qualification are committed with this delivery.

The final installed host suite passed 33/33 in 115.25s. Source and installed full
application smoke/system-font cases remain inside their existing 90s aggregate
budgets. Those durations cover many actions and do not claim a per-action SLA.
Writer exact-edge follow-up 6b4c14b is pushed to main.

## Continued-cell alignment qualification (2026-12-06)

SDK 0.18.4 permits center/bottom horizontal outer cell continuations. CellFlow
normalizes whole-cell measurement slack while preserving authored paragraph gaps.
Single rows plan all prefixes before emission; place_cell uses the known physical
frame and translates selected content/nested headers as one group. Connected spans
reuse that path. Root frames, logical measurements and canonical text/IDs do not
change. Exhausted cells retain aligned ink-free source-end carets. No ABI/model,
new widget/dependency or checkpoint-version change is introduced; writer is 0.1.13.

Four generated single-row/span center/bottom inputs were captured in a fresh bounded
Word 16.0.20625 process, without attaching to user sessions. Document macros were
disabled, sources opened read-only, no recent entries or printing, and fresh output
copies were used. Independent pypdf observations put each short marker once on
page zero: it is aligned within that physical cell occurrence, not globally moved
to the middle/end of the logical cell's concatenated pages. Word-resaved XML text
matches every input. Captured metadata/input/PDF hashes are reviewed in
 tests/reference/baselines/word-cell-alignment-16.0.20625.json.

The offline verifier regenerates exact input hashes and checks that observed policy
against native marker occurrence, plus source text conservation and direct/Poppler
ink envelopes. It does not launch Word in CTest. Exact font bytes, minimum-row
height conversion, row packing and whole-document pagination are outside that
comparison. Word/pywin32 remain optional reference equipment, not app dependencies.

Native layout tests cover short and long aligned content, intact tall-page controls,
authored before/after gaps, shifted nested frames/header occurrences, source hits,
canonical text once and exact Undo geometry. Rotated outer flow remains guarded.
The two-view native test clicks center/bottom ink positions, performs three UTF-8
insert/Undo cycles per alignment, edits via blank continuation endpoint carets and
checks readonly rejection. It owns one window containing two views, not two OS
windows. Existing native repaint, headers, spans and separator tests also run.
Isolated v20 recovery now verifies bottom alignment in its parent-span/nested graph.

Visually inspected artifacts include native row-bottom/span-center Poppler images
under build/layout/cell-alignment and the owned native capture
build/viewport/cell-alignment/cell-alignment-views.png. The Word row/span bottom
page-zero renders under build/word-cell-alignment-reference were also inspected.
This is Windows synthetic/injected-input evidence, not full physical/DPI,
sustained multi-window, accessibility or universal Word compatibility qualification.

Completed alignment campaigns:

| Campaign | Result | Log relative to repository |
| --- | --- | --- |
| Source host | 33/33 | build/Release/alignment-qualified-tests.log |
| Installed host | 33/33 | build/installed-font-tab/alignment-qualified-tests.log |
| Layout/PDF | 35/35 | build/layout/alignment-qualified-tests.log |
| Final alignment/Word-observation/Undo subset | 2/2 | build/layout/alignment-final-reference-tests.log |
| Installed native viewport | 9/9 | build/viewport/alignment-qualified-tests.log |
| Installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/alignment-qualified-tests.log |

Source host smoke/system-font variants took 49.77s/51.69s within their existing
90s cumulative per-test budget. These contain many actions, not per-action latency
guarantees. Engine commit 30572da and writer ADR commit 0484cd5 are pushed to main.

The final focused subset also requires exact restored marker top/baseline after
Undo, beyond restored frame equality. It passes 2/2 with the final reviewed Word
text-preservation flags and regenerated hashes. Installed host passes 33/33 in
94.83s, with aggregate smoke/system-font cases at 27.88s/29.19s. Both existing
90s per-test caps remain unchanged. No unresolved failed test remains.

## Tall span-row and row/cell property qualification (2026-12-06)

SDK 0.18.5 / engine 1321690 adds physical pieces inside an individually tall
logical row in a connected span, plus minimum-height tails larger than a page.
Writer 0.1.13 API/ABI remains; integration ADR 087 is committed as e921b66.
Public source graph/checkpoint v20 are unchanged. Static consumers were rebuilt.

Owned layout cases cover 50/600 UTF-8 lines, exact canonical source conservation,
logical height and closing flags, blank minimum tails, nested headers, source
hits/selections and aligned Undo. Independent pypdf extraction finds every direct
source line once and repeated headers on following pages. Native span_flow clicks
a continued tall-row line, checks its byte offset, edits/Undo three times and
observes publication in two views in one OS window.

Host modal cases cover physical and current-table percent cell width, default cm
units, clearing a request back to a source no-op, Cancel and one Undo; aggregate
mixed row rule/height/split display, scope changes, restored Keep existing/mixed,
explicit selected-row edits and Previous/Next navigation. A three-page minimum
fixture proves repeated headers do not multiply the width loaded by properties.
Widths operate on shared columns, not independent per-row grids or persisted
per-cell percentage fields. No-wrap/fit-text, default-margin inheritance,
recursive oversized child bands and rotated outer flow remain open.

Final campaigns (GUI suites ran serially):

| Campaign | Result | Log relative to repository |
| --- | --- | --- |
| Source host | 33/33 | build/Release/row-cell-final-qualified-tests.log |
| Installed host | 33/33 | build/installed-font-tab/row-cell-final-qualified-tests.log |
| Layout/PDF/model width conversion | 38/38 | build/layout/row-cell-qualified-tests.log |
| Installed native viewport | 9/9 | build/viewport/row-cell-final-qualified-tests.log |
| Installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/row-cell-qualified-tests.log |
| Owned UI capture campaign | exit 0 | build/row-cell-ui/smoke-capture.log |

Source/installed aggregate smoke and OS-font UI cases took 16.58/17.27 and
16.75/16.76 seconds respectively, within unchanged 90s per-test caps. These are
whole campaign durations, not an interactive latency SLA. The earlier discovery
logs retain failures for control lookup/default units and a fixed scroll threshold;
those are corrected in the final campaigns above. The native continuation remained
at page one / about 265 logical pixels: the final test compares its clicked
viewport, rather than incorrectly requiring more than 300 pixels.

Visually inspected artifacts: build/row-cell-ui/typelior.png.table-properties-1.png
and -3.png (actual Row/Cell controls), and
build/layout/span-row-fragments/tall-page-1.png (96-dpi Poppler PDF render).
No user docs/recovery/clipboard/Word sessions were used. This is Windows synthetic
and injected-input qualification, not full physical DPI, sustained multiple OS
windows, accessibility, new Word reference captures or universal DOCX parity.

## Cell options and live margin defaults (2026-12-07)

SDK 0.19.0 (engine 7bb77ee) adds CellOptions and live TableProperties.cell_margins;
writer 0.1.14 (0657f29) compares derived inline outline scale for paint invalidation.
All static source/installed consumers were rebuilt. Installed core discovery now
requires 0.19.0, deliberately rejecting the previous model/layout minor ABI.

Owned layout cases qualify ordinary wrapping, strict no-automatic-break lines,
explicit LF, fitted inline extent/caret/source hits without changing font height,
inherited versus explicit margins, independent nested defaults and exact Undo
frames. Source remains canonical. Native fitting scales outlines/advances per
explicit line; this is not independently observed Word character-spacing/autofit
or general OOXML equivalence. See writer ADR 088 for primary reference links.

Independent pypdf checks complete normalized wrapped/fitted UTF-8 text and the
visible no-wrap prefix. Cairo may discard glyphs wholly outside a cell clip from
PDF text; full hidden no-wrap text remains in the document, not promised in PDF
extraction. The first PDF assertion incorrectly ignored wrapped whitespace and
expected hidden no-wrap text; the corrected verifier reflects actual clip policy.

Host native cases use production nested Cell options / Default cell margins
callbacks, tri-state policy, explicit side masks, outer Cancel and one Undo. The
final regression opts out before a later default-margin change and requires
untouched explicit sides to retain their visible original values. Private refresh,
preflight and final commit use that same ordering. Dutch chrome uses existing tr().
Conditional v21 SQLite recovery checks exact complete payload reopening, option
flags/default margins, malformed flag rejection and Undo reopening; old v1-v20
profile cases remain green. No SQLite schema/background-publication change.

| Campaign | Result | Log relative to repository |
| --- | --- | --- |
| Final source host | 33/33 | build/Release/cell-options-final-qualified-tests.log |
| Final installed host | 33/33 | build/installed-font-tab/cell-options-final-qualified-tests.log |
| Final layout/PDF | 40/40 | build/layout/cell-options-final-qualified-tests.log |
| Installed native viewport | 9/9 | build/viewport/cell-options-qualified-tests.log |
| Installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/cell-options-qualified-tests.log |
| Owned UI capture | exit 0 | build/cell-options-ui/smoke-capture.log |

GUI campaigns ran serially. Source/installed total test durations were 56.13s and
63.36s; existing aggregate per-test 90s caps remain unchanged. The source UI capture
was inspected at build/cell-options-ui/typelior.png.cell-options-parent.png; its
layout is unchanged by the final ordering correction checked in both host suites.
The 120-dpi Poppler render build/layout/cell-options/page-0.png was inspected for
wrapped, clipped and condensed/expanded fitted text. New options use existing
widgets/CSS; no user data, clipboard or live Word session was accessed.

Remaining gates include independent row-specific cell grids, recursive oversized
child bands, floating flow, exact Word fit/autofit reference equivalence, physical
DPI/sustained multiple OS windows and full DOCX roundtrips. None is closed by
these synthetic Windows or injected-input results.

## Architecture audit and Word cell-policy references (2026-12-07)

The [interim report](ARCHITECTURE-STATUS-2026-12-07.md) includes implemented/planned
component diagrams, owner/worker data flow, a source-backed capability matrix and
explicit DOCX/embedding/performance gaps. Report links were checked against files;
the architecture PNG/SVG and short-fit comparison PNG were inspected visually.

Eight final deterministic synthetic cell-option inputs were captured in a fresh
bounded Word 16.0.20625 process. Existing sessions were refused, macros disabled,
inputs opened read-only and original hashes retained. Word-resaved table text was
preserved in all eight. Results under build/word-cell-options-reference-final are
summarized in tests/reference/baselines/word-cell-options-16.0.20625.json. The first
exploratory folder is not the reviewed baseline: its generator still contained a
duplicate body paragraph; the final generator removes it and fresh hashes/captures
were used. CTest regenerates final input hashes and consumes reviewed observations
without launching or requiring Word.

Independent Poppler word boxes prove the short-fit spacing policy: sum of expanded
individual natural glyph boxes matches the plain word width while their positions
span a wider cell. SDK 0.19.1 now reuses visual shaping-cluster advances for that
expansion, preserving outlines/font height. Compression, explicit LF, ordinary
wrapping and relative margin overrides are checked alongside it. Fixed-width Word
noWrap still wraps five lines, whereas native no-wrap remains one clipped line;
the verifier explicitly records this difference. Exact font bytes, border metrics,
rounding, single-cluster/tab expansion and general DOCX mapping are not certified.

| Campaign | Result | Log relative to repository |
| --- | --- | --- |
| Source host | 33/33 | build/Release/word-options-qualified-tests.log |
| Installed host | 33/33 | build/installed-font-tab/word-options-qualified-tests.log |
| Full layout/PDF/reference | 42/42 | build/layout/word-options-qualified-tests.log |
| Final option/reference subset after optional-target guard | 4/4 | build/layout/word-options-final-reference-tests.log |
| Final installed viewport | 9/9 | build/viewport/word-options-final-qualified-tests.log |
| Installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/word-options-qualified-tests.log |
| Fresh layout-only profile, no renderer requested | 2/2 | build/layout-headless-only/tests.log |

Source/installed total campaigns took 64.16s/79.71s with unchanged existing per-test
caps. GUI campaigns ran serially. The renderer-only option targets are now gated
by CAIRO_ROOT; the fresh headless configure/build validates the optional boundary.

One initial viewport campaign failed the existing blank aligned-continuation scroll
assertion. It did not reproduce in three diagnostic runs or three runs observing
the deferred reveal timer. The final fixture pumps 45ms of event-loop time before
scroll assertions, logs source/scroll values and reuses the process-local synthetic
input boundary to exclude ambient desktop input. The final complete viewport suite
passes 9/9. This hardening does not establish the original transient cause or prove
a production bug fix; full physical/stress qualification remains open.

Inspected comparison inputs are owned synthetic PDFs; their PNG crops use the same
physical raster scale. The screenshot does not imply pixel/font identity. No user
Word document, recovery database or native clipboard was accessed.

Engine behavior commit **5dd683a** and writer architecture/reference ADR commit
**cf163a6** are pushed to main. No checkpoint model/version change was needed
for SDK 0.19.1; static consumers were rebuilt.

## Recursive nested tall rows (SDK 0.19.2, 2026-12-07)

The existing row/span planner now recursively fragments oversized opted-in child
bands after reserving enclosing effective margins and header prefixes. It retains
canonical IDs, source UTF-8 bytes, logical heights and existing flat geometry.
Actual remaining first-page capacity is forwarded to the child; the two-level
regression rejects needless first-page postponement. No new public widget/model
API, dependency or checkpoint version is introduced. Writer remains 0.1.14 and
conditional persistence remains v21. All static consumers were rebuilt.

New host coverage: two/three nesting levels, child and parent vertical spans,
60/600-line source conservation, all-level native headers, ancestor/page bounds,
innermost hits, selection, text edit/Undo and original geometry restoration.
Exact/opt-out/oversized-header profiles reject without source mutation;
cancellation aborts safely. Four searchable PDFs pass independent pypdf checks;
direct and Poppler rasters have actual text and bounded ink. The inspected first
page now contains child text rather than only preceding parent content.

The native campaign edits a true continued child occurrence through two shared
views, six insert/Undo cycles, child column drags at 75/100/150 percent without
intermediate edits or parent width changes, repeated-header editing and readonly
rejection. It uses test-process NativeEvents and observes deferred reveal timers.
One owned OS window with injected events does not qualify physical DPI or
sustained multiple OS-window behavior. Final screenshot inspected:
`build/viewport/nested-row-fragments/nested-tall-views.png`.

Two newly generated synthetic Word probes were opened only by the bounded owned
Word 16.0.20625 runner (55-second campaign limit, no existing Word session).
Input/resaved/PDF SHA256 identities and all 61 source lines were verified. The
reviewed baseline is `tests/reference/baselines/word-nested-rows-16.0.20625.json`;
raw owned capture is `build/nested-word-capture`. Offline verification regenerates
and hashes inputs, checks native PDF text and explicitly records the difference:
Word preserves source but does not repeat inner headers on every data page;
native retains its all-level repeat policy. Word probes have 9/11 pages; native
PDF profiles have 8/16/8/8 pages. Required trailing Word paragraphs, different
header policy and metrics mean page/font/packing equality is not asserted.
These fixture generators are not a production DOCX importer/exporter.

| Final campaign | Result | Log relative to repository |
| --- | --- | --- |
| Source host | 33/33 | build/Release/nested-qualified-tests.log |
| Installed host | 33/33 | build/installed-font-tab/nested-qualified-tests.log |
| Full layout/PDF/reference | 45/45 | build/layout/nested-qualified-tests.log |
| New nested-row focused subset | 3/3 | build/layout/nested-final-focused-tests.log |
| Installed native viewport | 10/10 | build/viewport/nested-qualified-tests.log |
| Installed standalone core | 1/1 | ../turjan-docengine/build/consumer-full-core/nested-qualified-tests.log |
| Engine contracts | 1/1 | ../turjan-docengine/build/full/nested-qualified-tests.log |
| Renderer-free installed layout | 2/2 | build/layout-headless-only/nested-qualified-tests.log |

GUI campaigns were serial, with unchanged existing per-test limits. Final source,
installed, viewport and layout totals were 131.64s, 105.30s, 17.83s and 101.37s.
An earlier final source campaign passed 32/33: the existing rotated across-axis
navigation assertion reported source offset 1 rather than the next line. Retained
log: `build/Release/nested-navigation-original-failure.log`. Failure-only geometry/
key diagnostics were added without changing production behavior or assertions.
The focused diagnostic run passed 1/1, then both full host campaigns passed 33/33.
This does not establish the intermittent failure's cause or a production fix;
keep it open alongside physical/stress qualification, rather than hiding it as a
clean first-pass result. No timeout or correctness check was relaxed.

The native planner remains conservative for deeper/late partial-page packing.
Temporary retained natural child geometry adds memory and can be recomputed by
lookahead; no general incremental cache or new large-document performance claim
is made. Rotated/floating row flow, independent per-row grids, full DOCX exchange
and complete professional Word equivalence remain open.

Engine **f5d5505** and writer architecture ADR **b9333ef** are pushed to main.

## Placement foundation and first external corpus stage (2026-12-07)

SDK 0.19.3 adds only an atomic placement-edit symbol on existing anchored objects.
Source state/types and checkpoint versions are unchanged; writer stays 0.1.14.
It preserves IDs, immutable image pixels, linked stories and tables in frames,
rejects invalid anchors/cycles even when caught inside one edit, and supports
no-op/Undo/Redo. An isolated SQLite reopen confirms exact existing-field encoding
and original placement after Undo. No floating rendering/UI or DOCX engine I/O is
claimed: layout_document still explicitly rejects anchored objects.

The first three external packages (LibreOffice cell margins, pct width and
floating table) were explicitly fetched into ignored caches at a fixed commit,
with size/SHA256 and the pinned repository notice. Tests run offline and assert
selected OOXML properties; macro/document execution, XSD validation, engine import
and Word rendering are outside this first stage. No binary redistribution is
approved or performed. A fresh second-cache fetch and floating-fixture check also
passed. Cache corruption, wrong expectations and escaping paths reject.

| Focused campaign | Result | Log relative to host repository |
| --- | --- | --- |
| Source placement/recovery/corpus subset | 7/7 | build/Release/placement-corpus-tests.log |
| Installed placement/recovery/corpus subset | 7/7 | build/installed-font-tab/placement-corpus-tests.log |
| Standalone corpus fixture qualification | 4/4 | build/corpora/qualification-tests.log |
| Existing canonical graph regression, source | 1/1 | build/Release/placement-structure-tests.log |
| Existing canonical graph regression, installed | 1/1 | build/installed-font-tab/placement-structure-tests.log |
| Installed core consumer with new symbol | 1/1 | ../turjan-docengine/build/consumer-full-core/placement-tests.log |
| Engine core contracts | 1/1 | ../turjan-docengine/build/full/placement-tests.log |

These are focused core/persistence/fixture campaigns, not a newly completed full
GUI/rendering suite. No per-test caps or assertions were relaxed. The original
rotated-navigation intermittent failure recorded above remains unresolved and is
not claimed fixed by this model increment. The first standalone corpus invocation
omitted the multi-config Release argument and did not run; the corrected recorded
campaign used -C Release and executed all four tests.

See [floating-unit chapter](ROADMAP.md#floating-floating-units-shared-foundation-and-delivery-plan), tests/corpora/README.md and writer ADR 092 for the
remaining physical flow, interaction and DOCX interoperability gates.

## Initial DOCX interchange qualification (SDK 0.20, 2026-12-07)

Turjan++ 0.20 adds the optional `turjan::docx` component (writer ADR 093): bounded
in-memory OPC/ZIP/XML import and export of a declared strict profile, with
structured unsupported/normalization reports. Typelior `tests/docx` owns the
executable qualification. All inputs are synthetic or the three pinned fixtures; no
user document, recovery store, clipboard, network or font file is read.

| Campaign | Result | Log relative to this repository |
| --- | --- | --- |
| Engine core contracts with DOCX target | 1/1 | ../turjan-docengine/build/docx/docx-engine-tests.log |
| Source engine: roundtrip, independent ZIP/XML, 400 mutations, three pinned fixtures | 4/4 | build/docx-source/docx-qualification.log |
| Installed SDK consumer, same suite | 4/4 | build/docx-io/docx-qualification.log |
| MSVC AddressSanitizer build: roundtrip, ZIP/XML, 400 mutations | 3/3 | build/docx-asan/docx-asan-tests.log |
| MSVC AddressSanitizer, separate `mutations.py --count 1200` import/export run | 1200/1200 safe (596 accepted, 259 rejected, 345 unsupported reports) | build/docx-asan/docx-asan-mutations-1200.log |
| Word 16.0.20625 open/save/PDF of two exported documents, then strict re-import | 2/2 | build/docx-source/word-capture/manifest.json |

The roundtrip compares source order, effective character/paragraph properties, owner
spans, table/row/cell properties and visible borders independent of IDs, plus
deterministic bytes, source immutability, bookmarks/styles, unsupported rejection
and cancellation. Hostile packages (non-ZIP, traversal, case-duplicate names, macro
part, DOCTYPE) reject; numbering, drawings and floating tables report a specific
code and need explicit opt-in. The mutation campaign changes numbers (overflow,
negative, non-numeric), removes or duplicates nodes, flips bytes, truncates, swaps
values and nests tables 200-5000 deep; 1200 mutations under ASAN, including export
of accepted models, gave no crash, hang or memory-error report. The pinned
fixtures still reject strictly (floating table, negative indent, autofit) and their
explicitly converted models roundtrip.

Word opened both exports read-only in a fresh bounded instance, saved DOCX copies and
exported PDFs; input and output hashes are recorded and the strict importer reads
Word's copies with equal semantics. No existing Word session was used.

**Limits.** This establishes interchange of the declared profile on Windows/MSVC.
It is not an arbitrary-document compatibility score, XSD validation, Word
pagination or pixel equivalence, coverage-guided fuzzing or a security proof, and it
says nothing about leaks, Linux or macOS. The first ASAN configuration accidentally
dropped /EHsc, which breaks exception unwinding; it was discarded and the reported
run used a rebuild with /EHsc. Fields, numbering, hyperlinks, comments/revisions,
headers/footers, images and floating objects are reported, not converted. Typelior
has no Open/Save As workflow in that increment; the workflow followed in SDK 0.20.1 (next section) and the DOCX I/O executable remains test equipment.

## DOCX Open/Save As and real-document normalizations (SDK 0.20.1, 2026-12-07)

Turjan++ 0.20.1 adds `Edit::replace_document` and `DocxOptions::first_id`; Typelior
gets *Open DOCX*, *Save* and *Save as DOCX* (File menu), a replacement confirmation, an
omission dialog and atomic saving ([DOCX chapter](ROADMAP.md#docx-docx-support-plan)). The importer treats
three differences that keep the visible result as information instead of omissions:
autofit tables (saved grid kept), theme-relative colors (explicit RGB used) and
character styles (flattened). Fields, objects, lists, hyperlinks and the rest stay
reported, because layout cannot display them yet. All inputs are synthetic or the three
pinned fixtures; native tests use a private temporary folder.

| Campaign | Result | Log relative to this repository |
| --- | --- | --- |
| Engine core contracts, DOCX build (replacement atomicity, frontier, selection) | 1/1 | build/final-0.20.1/engine-tests.log |
| Engine full build (renderer) | 1/1 | build/final-0.20.1/engine-full-tests.log |
| Installed core consumer with `replace_document` | 1/1 | build/final-0.20.1/consumer-tests.log |
| Source DOCX suite: roundtrip incl. open into live document, ZIP/XML + normalizations, 400 mutations, pinned fixtures | 4/4 | build/final-0.20.1/docx-source-tests.log |
| Installed SDK DOCX suite | 4/4 | build/final-0.20.1/docx-io-tests.log |
| Complete Typelior CTest (source mode, includes `typelior-docx-workflow-model` and the native smoke with the DOCX stage) | 39/39 | build/final-0.20.1/typelior-all-tests.log |
| MSVC AddressSanitizer DOCX suite, with /EHsc | 3/3 | build/final-0.20.1/asan-tests.log |
| MSVC AddressSanitizer `mutations.py --count 1200` | 1200/1200 safe (701 accepted, 259 rejected, 240 unsupported reports) | build/final-0.20.1/asan-mutations-1200.log |

`typelior-docx-workflow-model` saves a synthetic document, opens it into a live
document with a tracked selection, checks one "Open DOCX" history step, Undo/Redo, the
restored selection and a roundtrip of the opened state through the recovery codec with
its advanced ID frontier. It checks that a declined open or save changes nothing, that
approved omissions are applied, that garbage, missing and oversized files and a failing
font-preparation hook leave document and history unchanged, and that a blocked
temporary path leaves an existing destination untouched while a normal save replaces
it. The native smoke stage saves and reopens the smoke document with its tables and
styles, checks the title asterisk, the single history step, a valid selection, typing
and a published layout in the replaced document, Undo, Redo and rejection of a corrupt
file. The native file chooser and the modal dialogs are not automated.

The pinned fixture `tablePreferredWidth` now imports strictly (with the autofit
notice); `table-cell-margin` still stops on its negative indent and `table-floating`
on `tblpPr`. Mutation outcomes shift from rejection to acceptance as more differences
become information; ASAN again reported nothing.

**Known intermittent failure, unchanged.** The existing rotated-cell navigation
assertion in the native smoke ("Rotated cross-line ... actual=1", followed by an access
violation in its own failure diagnostic, which dereferences a layout that is not
available) failed in 11 of 27 direct runs of the new build over this session and in
3 of 12 runs of an older installed-mode build without these changes. In the paired
comparison that alternated both builds to cancel machine drift, the older build failed
3 of 8 and the new one 1 of 8. The rate varied strongly over time (5 of 6 runs failed in
one series, 1 of 6 in a later one), and a six-run experiment with the title refresh in
`status()` disabled did not show it, but the unmodified new code then failed 2 of 14,
so no link to this change is established. The failure sits in a stage that runs
before the DOCX stage. It remains open, as recorded earlier; the complete CTest run
above passed.

**Word reference of the normalizations.** Word 16.0.20625 opened two exports read-only
in a fresh bounded instance, saved DOCX copies and exported PDFs (manifest
`build/docx-source/word-normalizations-capture/manifest.json`, no existing session): the
autofit `tablePreferredWidth` fixture after strict import and export, and a package with a
chained character style. The character-style copy imports strictly and compares equal to
the original, so the flattened formatting survives Word. For the table Word kept the
percent width and fixed layout, but recalculated the grid from its own text width (total
5545 instead of 5413 twips, +2.4%, about the 216 twips of cell padding), so `compare`
reports a table width difference. The initial explanation attributed this to Word's
percentage basis. The later SDK 0.20.3 controlled probes below refine that finding:
this is the default/legacy mode-12 behavior; modern mode 15 excludes that margin
overhang. The numbers here remain evidence for that legacy capture. Theme-color
normalization was not captured with Word.

**Limits.** Windows/MSVC only. The Word check for the normalizations covers autofit and
character styles only (above); the earlier open/save check still covers the two synthetic
exports (their input hashes were unchanged). Import and export run on the GUI thread; the DOCX path is not
remembered across sessions; very large files, network paths and fsync durability are
unqualified.

## Independent DOCX review (2026-12-07)

Reviewed engine b7a5436 and host d6d3fb1. Re-ran the installed DOCX suite: 4/4,
including the deterministic mutation campaign, in 38.40s
(`build/docx-io/review-2026-12-07.log`). The current source-host
`typelior-docx-workflow-model` also passed 1/1
(`build/Release/review-docx-workflow.log`). These are focused checks; the earlier
39/39 application campaign was not repeated for this review.

Additional synthetic inputs in ignored `build/docx-review` expose two uncovered
normalization cases: a 2000-twip, one-column autofit grid becomes 9026 twips after
strict conversion, and theme ink with an automatic explicit value is accepted as
information and exported as automatic ink. No Word/pixel comparison was run for
these probes. Code review also found that undoing Open restores document content
without restoring the previous `docx_path_`; Save still uses the newer path.
The latter is a source-level workflow finding, not a newly executed native test.

These are open correctness gates in DOCX-PLAN D2. Existing passing tests do not
establish preservation for these cases. No production source was changed in this
review; follow-up fixes need targeted regression tests before adding more features.


## Planning consolidation (2026-12-07)

[ROADMAP.md](ROADMAP.md) now contains the shared phases, table/formatting/floating/
DOCX plans and phase 2/3/4 delivery journals. The old paths retain section aliases
and links, without independent checklists. Current summaries distinguish initial
DOCX support and recursive table fragmentation from the broader open gates.
Historical measurements and their dates retain their original scope.

This is a documentation change. Verified preservation of all 577 source checklist
entries during consolidation, 201 migrated heading aliases, valid local file and
consolidated-anchor links, and no remaining checkboxes in the eight legacy files.
No code tests or new Word captures were run for the consolidation; the previous
DOCX review evidence above remains unchanged. Migration/link-check artifacts are
in ignored build/planning-consolidation-2026-12-07.


## Superseded planning files removed (2026-12-07)

After consolidation, the eight compatibility-only roadmap/feature/phase files
were removed at the user's request. Links in guides, source designs and ADRs now
point directly to the relevant ROADMAP.md chapter, including old section targets.
The earlier compatibility-link description records the intermediate migration
state; those files are no longer maintained. Architecture, API, source designs
and qualification evidence remain independent documents. No production code was
changed and no code test campaign was repeated for this documentation cleanup.


## D2 preservation and file safety (SDK 0.20.2, 2026-12-07)

Implemented the three review findings: replacement history invalidates the DOCX
file association (Save As required), saved equal/narrow autofit grids are retained,
and theme color notices require real RGB fallback. The replacement marker reuses
the engine mutation log, including grouped Undo/Redo; it adds no authored value or
checkpoint extension. Ordinary adjacent history retains its file association.
Save also rejects a changed snapshot after modal approval before writing.

A dedicated serial native DOCX smoke stage checks the filename, Save activation,
Save As and direct Document Undo/Redo routes, in addition to the existing complete
application smoke. It uses only bundled fonts and synthetic temporary files.

Final Windows/MSVC 19.44 qualification, after the history marker refinement:

| Campaign | Result | Retained evidence |
| --- | --- | --- |
| Full engine build and core contracts | 1/1 | engine `build/full/d2-core-final.log` |
| Installed core consumer, replacement/Undo/Redo notification | 1/1 | engine `build/consumer-d2/d2-installed-core.log` |
| Source DOCX suite: roundtrips, independent ZIP/XML, 400 mutations and pinned fixtures | 4/4, 62.75s | `build/docx-source/d2-final-tests.log` |
| Installed SDK DOCX suite | 4/4, 53.76s | `build/docx-io/d2-final-tests.log` |
| Complete source Typelior suite, including both native smoke stages | 40/40, 61.94s | `build/Release/d2-full-tests-final.log` |
| Installed writer/engine Typelior build | Passed | `build/installed-font-tab/d2-final-build.log` |
| Installed Typelior DOCX native and workflow-model tests | 2/2, 0.93s | `build/installed-font-tab/d2-focused-docx-tests.log` |

The independent package cases assert exact saved narrow/equal grids through two
conversions, including nested tables. Six theme-color locations cover explicit
RGB, automatic/missing fallback, approved partial import and invalid hexadecimal
values. The first run exposed an overly broad test assertion that inspected the
first paragraph-mark highlight instead of the yellow run highlight; the assertion
was corrected and the complete source/installed suites above passed afterward.
The final suites use the existing mutation corpus without changing its count.

Installed-host configuration exposed a stale writer package dependency on engine
0.19.0, hidden by source mode. Writer 0.1.15 now requests engine 0.20.2 in both source
configuration and its installed CMake package. The installed host was rebuilt
against the refreshed engine and writer before the two focused tests. The writer
widget API, authored model and checkpoint v21 are unchanged; consumers reading the
new Change flag must rebuild against the current SDK. The full installed host
suite was not repeated; only the two rebuilt DOCX targets were qualified there.

Offline verification also passed for both retained Word 16.0.20625 open/save
captures in `build/docx-io/word-third`: their original and saved package hashes
remain unchanged. This reuses existing synthetic captures and checks strict
semantic interchange, not a new Word session or a pixel/theme-color comparison.

**Limits.** Windows only. The known intermittent rotated-cell navigation failure
remains a separate open gate; this passing full run does not establish its cause
or fix. Existing cached-build shared-intermediate-directory and recovery-test
shadowing warnings remain; this was not a clean-machine qualification. Percentage
width semantics, actual theme palette/tint/shade resolution, broader DOCX coverage,
missing-font reporting, localized coverage notices and cancellable background I/O
remain open. Native history checks invoke the actual application/model routes;
they do not simulate physical keyboard shortcuts or native file-picker interaction.


## Modern percentage-table measurement (SDK 0.20.3, 2026-12-07)

**Finding and behavior.** The previous normalized-table capture used Word's
implicit compatibility mode 12. Seven fresh synthetic controls distinguish its
cell-margin overhang from modern mode 15. In a 10000-twip text extent, a 60% table
without borders measured 6000 twips with zero margins, 6130 with 108-twip cell
margins and 6480 with 300/500-twip margins in mode 12. Explicit mode 15 retained
6000 with margins, including a 720-twip indent. Source hashes were preserved.
The first attempt used intentionally minimal independently generated OPC inputs
which the engine accepts but Word rejected as damaged; the controls were then
converted to complete engine OPC packaging before the successful bounded capture
(`build/percent-probe-canonical-capture/manifest.json`). No user Word was attached.

The engine now shares private table_width_budget between native layout and DOCX
export. Percent widths use the full containing text extent before indent; nested
parents are cell content extents. Export writes an explicit mode-15 settings part,
relationship and content type. Reader follows the settings relationship and reads
only compatibilityMode. Legacy/default/unknown percentage tables are unsupported
in strict import; approved partial import keeps that notice and uses modern
semantics. The pinned tablePreferredWidth corpus case therefore needs explicit
opt-in again, because autofit being informational does not prove legacy percent
preservation. Pinned upstream source bytes/hashes were not changed.

**New reference evidence.** Eleven synthetic snapshots produce actual engine DOCX
and native PDFs, with exact native formula/Undo/resize assertions and a source-
hashed retained Word baseline. Fresh Word 16.0.20625 opened these inputs read-only,
saved copies and exported PDFs using the existing bounded owned-process runner:
`build/layout/percent-widths-word/manifest.json`. All inputs stayed unchanged,
all captures used mode 15 and one page. The baseline records source/saved/PDF
hashes, grid widths and independently extracted Alpha/Beta origins. Offline
verification checks native PDF positions and OPC widths, input hashes and exact
retained deltas; it never starts Word.

**Remaining measured difference.** Word's bordered grids remain 3-10 twips narrower
than the native width in the top-level percentage cases, and 6.4 twips in the
nested cases. The physical-width control keeps its exact grid width. Text-origin
deltas are retained separately in the baseline. Three additional border controls
(`build/percent-border-probe-word`) confirm that outer-border handling needs its
own refinement. No fitted correction constant or relaxed equality claim was
introduced. The retained-baseline test explicitly reports this limitation.

Final Windows/MSVC qualification:

| Campaign | Result | Retained evidence |
| --- | --- | --- |
| Full engine build/core contracts | 1/1 | engine `build/full/percent-core.log` |
| Source headless DOCX suite, including 400 mutations and pinned corpus | 4/4, 48.49s | `build/docx-source/percent-tests.log` |
| Installed headless DOCX suite | 4/4, 88.58s | `build/docx-io/percent-tests.log` |
| Full installed layout/PDF/reference suite, including both new percent tests | 47/47, 90.72s | `build/layout/percent-tests-all.log` |
| Fresh renderer/docx-free layout configure/build/tests | 2/2, 0.34s | `build/layout/percent-layout-only-config.log`, `percent-layout-only-tests.log` |
| Complete source Typelior suite | 40/40, 80.64s | `build/Release/percent-tests.log` |
| Installed Typelior build and focused DOCX native/workflow tests | 2/2, 1.18s | `build/installed-font-tab/percent-build.log`, `percent-tests.log` |

A fresh two-case general Word open/save campaign also passed strict semantic
reimport/compare with the updated installed CLI: docx-flow and docx-tables in
`build/docx-io/word-modern/manifest.json`, both mode 15, with input/saved hashes
verified by tests/docx/verify-word.py. The eleven width captures and these two
cases are fresh Word runs, not reuse of the previous mode-12 packages. The older
captures remain historical evidence at their original hashes. No tests were
relaxed or skipped to get the complete source/layout suites green. The installed
host campaign is focused, not a repeat of its entire 40-test suite.

Windows only; this does not qualify exact border metrics, general settings,
legacy table emulation, arbitrary DOCX fidelity, OS input or full pagination.
The existing rotated-cell intermittent failure remains a separate open gate.
Cached-build MSB8028 shared-intermediate-directory warnings remain; this was not
a clean-machine qualification. The new percent-width target compiled without a
new source warning.


## Rotated navigation and native-test input (writer 0.1.16, 2026-12-07)

**Controlled reproduction.** The previous intermittent smoke failure also lost
current geometry. The smoke changed only e_keysym when injecting orientation
arrows. Windows FLTK compose() inspects e_text before bindings; native polling
can update that global even when the fixture dispatcher ignores desktop input.
An intentionally stale, test-owned printable payload reproduced the failure
without timing dependence: revision 1 became 2 and the simulated arrow inserted
text. This safely failed with a source-invariance diagnostic in
`build/viewport/navigation-original-probe.log`. It explains the old offset-1 and
null-layout combination; the prior failing diagnostic dereferenced that null.
This was an invalid synthetic input event, not evidence that a valid physical
arrow inserts text in production.

NativeEvents::key now supplies FL_KEYDOWN, key/original-key, modifiers, empty text,
zero length and reset composition, restoring every changed field on success or
exception. The smoke's orientation arrows use it and assert identical source
snapshot before checking position. Failure diagnostics now check current layout
before reading geometry. Original next-line assertions and time limits remain.
Production compose/IME dispatch is unchanged.

**Separate widget defect.** With valid synthetic keys, the stronger counterclockwise
reverse case selected offset 12 in the second line and returned to offset 5 in
the first, despite explicit placement at offset 0. A previous physical navigation
goal survived select(), including a rotation change. Writer 0.1.16 resets only
that existing view-local goal on explicit selection. No authored value, history,
layout geometry, checkpoint or public API shape changes; SDK remains 0.20.3.

**Qualification.** The installed rotated-navigation fixture owns two real FLTK
windows over one model/session. Each run performs 400 cycles / 1600 keys across
both rotations, reverse arrows, Shift selection and zoom 75/100/125/150 percent.
Before every key it deliberately contaminates incoming text/composition; it
checks restoration, source identity and caret outcomes. Thirty consecutive runs
passed (12000 cycles / 48000 keys) in 14.37s
(`build/viewport/navigation-repeat-tests.log`). The complete installed viewport
suite passes 11/11 in 14.83s (`build/viewport/navigation-all-tests.log`). Source
Typelior passes 40/40 in 95.97s (`build/Release/navigation-all-tests.log`).

The unchanged source application smoke also passed six consecutive repetitions
in 151.37s (`build/Release/navigation-repeat-tests.log`), in addition to the one
in the full 40-test run. The rebuilt installed host also passes 40/40 in 70.57s
(`build/installed-font-tab/navigation-all-tests.log`) and two further smoke runs
in 46.04s (`build/installed-font-tab/navigation-repeat-tests.log`). Together with
the one smoke in each complete campaign, all ten full application smoke runs
passed. GUI campaigns were serial; assertions and per-test limits were unchanged.
The installed package was refreshed before viewport and installed-host builds;
writer is 0.1.16 and engine remains 0.20.3. The controlled stale-payload test and
the reverse-navigation regression establish the causes; repeated green runs are
additional qualification, not their sole explanation. Other physical keyboard,
IME, per-monitor DPI, rotated table flow and large-document stress gates remain
open. Windows only; cached-build warnings do not establish clean-machine packaging.
The preview executable is a separate build copy so viewing it does not lock the
linker's output. Its existence is not an automated test against user recovery.

## Supplied DOCX/PDF preservation campaign (2026-12-07)

Current SDK 0.21.0, writer 0.2.0, fontchooser 0.2.1. Inputs are explicitly supplied
local documents, copied/read-only under ignored build/user-docx-2026-12-07. Their
contents, original names and SHA-256 reports are not redistributed.

Initial reproduction: two large samples failed on legal negative Word margins;
one on omitted-grid rows; the small nested-table sample failed strict import on
heading outline levels and then native rendering on an oversized intact row. A
fifth sample remains outside the conditional-style/paragraph/inline profile.
The font chooser separately fails a real popup mouse click on a preselected row
under the original release policy; release-always corrects it.

Implemented: canonical outline 0..9 plus optional style inheritance, conditional
checkpoint v22, strict DOCX mapping/validation; legal fixed-margin/sparse-grid
unsupported reports; Save disabled until explicit Save As after partial import;
rotated auto-height text wraps within its cell width. Synthetic cases cover each
new property/policy without publishing private source text.

Local run-003 (repeated with final XML-default suppression in run-004): **five pairs, one admitted/preserved, four unsupported, zero
unexpected failures**. The admitted sample preserves semantic body/cell text and
formatting over two exports/reopens, recovery re-encoding and exact retained line
geometry. Original DOCX hashes remain unchanged. Native PDF has three pages and
all three pages render pixel-identically before/after roundtrip at 96 dpi.
Information counts fall after theme RGB/proofing normalization; this is not lost
layout and is excluded from geometry comparison.

Visual inspection of all three native pages and supplied Word pages finds close
first-page typography but remaining rotated-cell wrapping/row-height differences
and a different amount of following text on pages 2/3. Word's PDF also has three
pages. Equal page counts are not Word fidelity. Poppler reported an unavailable
LibreBaskerville display font on the supplied PDF; the first-page observation
must not become an all-font pixel-equivalence claim. The other four documents
remain explicit profile gaps (sections, fields, images, sparse grids, conditional
styles/paragraph behavior). No arbitrary-DOCX, unsupported-content preservation,
clean-machine, non-Windows, physical-input or performance claim is made.

Final source/installed/test matrix follows below.

Qualification caught two additional signals: the percentage-width source-hash
baseline rejected a redundant default outline emitted into styles.xml. The writer
now suppresses that default; the retained eleven inputs/hashes and tolerances
were not changed. The 125% native style-pane capture also differed in 432 text-edge
pixels during the loaded campaign. Three immediate serial repeats passed with
no style-pane source change. This is a retained intermittent repaint/test signal,
not a claimed fix from the DOCX work; final campaign results follow.

### Final SDK/package qualification

| Boundary | Actual outcome | Evidence under ignored build folders |
| --- | --- | --- |
| Engine 0.21 core / installed core consumer | 1/1 + 1/1 | full/outline-final-tests.log, consumer-full-core/outline-tests.log |
| Fontchooser 0.2.1 / installed consumer | 3/3 + 1/1 | native/mouse-final-tests.log, consumer/outline-tests.log |
| DOCX source / installed consumers | 4/4 + 4/4, including 400 damaged-package mutations each | docx-source/outline-final-tests.log, docx-io/outline-tests.log |
| Canonical layout/PDF/reference | 46/47 initially; unchanged retained percentage inputs pass 2/2 after redundant default suppression | layout/outline-tests.log, outline-percent-final-tests.log |
| Source application/model | Last campaign 39/40; test fixture corrected to mark a direct outline override as direct, then focused case 1/1 | Release/outline-qualified-tests.log, outline-model-final-tests.log |
| Installed application/model | 40/40 | installed-font-tab/outline-qualified-tests.log |
| Supplied private pairs, source and installed | 1 admitted/preserved, 4 unsupported, 0 unexpected failures each; source/installed line geometry identical | user-docx-2026-12-07/run-004 and run-005-installed |

The model-fixture correction changes no production code: Edit::set_style keeps
the existing explicit StyleOrigin contract. Both derived-style and direct body
outline overrides now pass DOCX/recovery checks. GUI suites ran serially. The
retained 125% repaint signal above remains an intermittent qualification limit,
even though three focused repeats and the final installed 125% case pass.

Viewport SDK/installed-writer campaign: **11/11** (build/viewport/outline-tests.log),
including rotated navigation, native partial repaint/editing, nested/span/header
flow, cell alignment and independent PDF checks. The final source and installed
private campaigns agree exactly on retained line geometry.

Committed component basis: engine 72f26bc (0.21.0), writer dc0e336 (0.2.0),
fontchooser c73ae36 (0.2.1). Test builds were rebuilt together; provided original
DOCX hashes still match the captured local inputs. Normal user recovery stores,
clipboard and running user previews were not used as test state.

## Mixed tables/paragraph selection correction (SDK 0.22 / writer 0.3)

Controlled reproduction: build/viewport/select-original-test.log fails native
Select All on a generated paragraph/table/paragraph document with 'Text edit
cannot cross a table'. The owner clarified that dragging across multiple tables
with an intervening paragraph must have the same continuous scope as Ctrl+A.

The engine now represents mixed block intervals via independent collapsed live
anchors, common-story ownership and exact paragraph boundary bytes. Boundary
table blocks close over all owned cells; ordinary grid and paragraph selection
remain separate. selected text/paragraphs, format/case, Delete/replacement and
canonical overlay geometry consume the same scope. Existing Edit/history primitives
preserve outside prefixes/suffixes and restore IDs/independent carets. A table-only
range inserts its surviving paragraph at the actual block boundary.

The owned model regression exercises forward/reverse ranges, table-paragraph-table
endpoints, half-open paragraph scope, character formatting/case, malformed UTF-8,
replacement/Delete All and Undo. The native regression exercises Ctrl+A from a
cell, themed blue selection pixels, readonly, actual mouse press/drag/release,
replacement and Undo. Mixed geometry visits retained lines/cells once; this is
not a measured large-document latency/performance certification.

Plain-text clipboard uses TAB/LF projection; rich table clipboard and exact partial
row/cell boundaries across different tables remain open. Header/note stories are
not part of main-body Ctrl+A. Selection is transient and no recovery/DOCX wire
format changes. Complete Word selection/platform/IME parity is not claimed.
Final source/installed/native results follow after qualification.

The new core model passes alongside six existing text/word/character/style/grid/
merge regressions (7/7). Engine core and its installed consumer pass 1/1 each.
The first native campaign passes 11/12; its remaining old cell clipboard fixture
assumes Ctrl+A is cell-local. That probe now explicitly calls the scoped editor
command, while the new native document fixture checks actual global Ctrl+A.
The focused native pair then passes 2/2. Repaint's two cell-scoped probes similarly
retain explicit scope instead of silently adopting document scope.

The initial new color assertion ran without draining initial native paint; the
fixture now settles its test-owned window and supplies an explicit selection
palette, as the existing repaint suite does. The same >2000 themed-pixel threshold,
readonly and actual pointer/keyboard assertions pass. No production repaint rule
was weakened to pass that fixture. Mixed selection geometry and the paint share
the same source scope. Source application campaign results follow.

The full source campaign initially passes 40/41. The remaining old table fixture
asserted that TextEditor::select itself rejects different-cell endpoints. Mixed
editor scope now intentionally uses two collapsed registrations; the required
canonical guard remains Document::track's prohibition on a single cross-story
LiveRange. The fixture tests that canonical guard directly and then preserves its
existing cell replacement scenario. Its focused rerun passes 1/1; no production
selection rule was weakened to hide that expectation change.

### Final mixed-selection qualification

- Source application/model suite: **41/41**, including the new mixed model,
  existing grid/cell cases and unchanged DOCX/recovery workflows
  (build/Release/block-qualified-tests.log, 73.59 s).
- Installed SDK/writer viewport suite: **12/12**, including actual Ctrl+A,
  table-paragraph-table drag/theme pixels, readonly, replacement/Undo, existing
  repaint/rotation/grid/nested/paragraph/clipboard cases and independent PDF
  (build/viewport/block-qualified-tests.log, 13.48 s).
- Engine core and installed core consumer: **1/1 each**
  (engine build/full/block-final-tests.log and consumer-full-core/block-tests.log).

Native campaigns ran serially. No private files, recovery databases or OS clipboard
were used as test input/state. This closes the scoped mixed-selection correction,
not full physical-device/DPI/large-document or Word clipboard/partial-cell parity.

## Missing bottom strokes in cell text (2026-12-08)

Hans reported clipped 13 pt text next to an intact 11 pt cell, including immediately
after Open. Supplied DOCX files were inspected read-only; no original document,
Word PDF, recovery store or native clipboard was modified. Initial whole-raster
checks did not reproduce the screen defect. A synthetic native fixture with a
baseline at page pixel 768 then reproduced it at Windows 125% display scale.

The first controlled run with the previous installed writer fails the new ink
assertion: **419149 / 534044** native/untiled RGB ink units (about 21.5% missing).
FLTK 1.4 GDI expands scaled image caches by one pixel and rounds negative window
positions toward zero. At a tile seam the next tile overwrites the stretched or
misaligned bottom strokes. Correcting image dimensions alone still gives
**458970 / 534044**, so the placement phase must also enter the raster origin.
The final correction lives only in fltk-writer's private native tile presentation;
engine layout, glyph advances, document contents, DOCX and PDF are unchanged.

The installed writer 0.3.1 fixture checks four neighboring scroll offsets against
an untiled production raster, retaining a 2% ink tolerance. Observed pairs:
**533973/534044, 534004/534019, 534081/533937, 534045/533975**. Each difference is
below 0.03%. Captured PNGs visibly retain the bottom serifs and periods. Both the
paper and selected-ink tile variants share the correction, and the original local
repaint/cache limits still pass (typing damage 2340/622336 logical pixels).

- Installed writer/engine viewport suite: **12/12**, serial, 19.48 s;
  build/viewport/cell-ink-qualified.log. Includes the controlled screen regression,
  nested tables, selections, rotation, partial repaint and independent PDF checks.
- Original failure: build/viewport/cell-ink-original.log. The intermediate size-only
  experiment was incomplete and is not the final implementation.
- Native artifacts: build/viewport/selection-cells-650.png through -653.png and
  the explicit untiled reference PPM. These are generated synthetic data.

Actual display qualification is Windows at 125%, not every physical device,
monitor transition or non-Windows platform. This closes the reproduced clipping
bug; it does not establish Word layout parity or the remaining DOCX D2 profile.

Final source application qualification: **8/8**, serial, 65.44 s
(build/Release/cell-ink-application.log): document workflow, application smoke,
native DOCX workflow, style pane at 100/125/150/200 and system font UI. The source
application was relinked against the corrected writer; the installed 12/12 suite
separately consumes writer 0.3.1. Existing broader model tests from the previous
41/41 campaign were not rerun because canonical model/file code did not change.

## DOCX D2: rotated paragraphs inside final peer-height frames (2026-12-08)

**Delivery: engine 0.22.1, writer 0.3.1 unchanged.** No public type, ID/history,
checkpoint or XML feature coverage changes. Direct top-aligned rotated paragraphs
share one full cell frame and are reflowed after larger peer/span row heights
resolve. Multiple paragraphs and their before/after spacing advance across the
columns. AutoFit measures the same resolved columns. Provisional horizontal
issues are recomputed for that direct story, so a tall peer can resolve an earlier
narrow-frame overflow without retaining a false layout error.

The first new installed consumer fixture fails against the old engine:
"Rotated paragraph did not use resolved peer row height"
(build/layout/rotated-frame-original.log). Seven owned fixtures now require the
final frame, independently counted physical fit widths, no remaining overflow
and exact production-DOCX reopen frames/baselines. Eight exact 15 pt horizontal
lines yield a 2616-twip row and 2400-twip rotated inline frame; long text occupies
five columns, a second paragraph six. A 20-line peer and narrow rotated column
yield 6216/6000 twips and two columns, including removal of stale provisional
issues. Nested parents explicitly model Word's required final cell paragraph;
automatic minimal-tail insertion remains a separately reported normalization.

### Actual Word and visual evidence

Seven production-engine DOCX inputs were copied to immutable build inputs and
captured read-only with Word 16.0 build 16.0.20625. The final bounded runner closed
normally (build/rotated-frames-word-qualified). Source/PDF hashes, actual rotated
PDF text/origins and font names are retained in
 tests/reference/baselines/word-rotated-frames-16.0.20625.json.
All seven Word/native text column breaks agree. The offline CTest oracle checks
those breaks, source hashes and unchanged explicitly recorded origin differences.
Fourteen PDF pages were rendered and the paired contact sheet inspected at
build/rotated-frame-review.png. This is measured column-break compatibility,
not exact font-byte, border/outer-row or general page-layout equivalence.

Exploratory standalone/all-rotated, minimum and exact Word probes show further
policy differences: Word may keep an auto row short and let columns exceed its
cross axis. The native bounded intrinsic profile remains explicit; physical
center/bottom and rotated stories owning nested grids retain their earlier flow.
The supplied historical Word/native page-two pair was rendered and inspected:
rotated auto-height and the following text's page placement still differ.

One early live capture overlapped a producer regenerating its owned inputs and
failed on a Word-locked synthetic file; the bounded runner timed out and stopped
only its verified test-owned process. The initial headless batch therefore had
47/48 passes. Capture/generation were then ordered and immutable copied inputs
used; no user document or existing Word session was modified. The focused frame
and offline Word pair passes 2/2 (build/layout/rotated-frame-word-qualified.log).

### Supplied documents, read-only local campaigns

The current five-file folder runs through two semantic DOCX reopen cycles,
checkpoint recovery and native geometry comparisons with **1 preserved,
4 unsupported, 0 unexpected errors** under
build/user-docx-2026-12-08/rotated-current/report.json. Document.docx now has hash
852ffe914bd6dfa13d91752da318a6e7e5789f2ab6f675d316561c93ddc3a2e8 after the user's
resave; its three-page, 70-paragraph/five-table layout remains stable after both
cycles with zero layout issues. Its unchanged neighboring PDF is not assumed to
be a new validated reference for the changed DOCX bytes.

A separate campaign uses the retained matched original DOCX/Word-PDF pair
(hash 658afc33479761e84a28f1c94ea4a5ba21702e5dfcec6f763c2cbd6345320b93):
**1/1 preserved**, zero issues, 70 paragraphs/five tables/three pages and exact
reopened line geometry (build/user-docx-2026-12-08/rotated-original/report.json).
Equal three-page totals are not treated as visual parity. None of these private
DOCX/PDF inputs or generated captures is checked in. The other four documents
still need fixed/multiple-section, sparse-grid, conditional-style, field/image
and contextual-spacing work; this increment does not increase admitted coverage.

### Application and native qualification

- Source application/model suite: **41/41**, serial, 114.53 s
  (build/Release/rotated-frame-qualified.log), including native file/recovery,
  style panes at 100/125/150/200, font UI and existing model/file fixtures.
- Installed native viewport final suite: **12/12**, serial, 14.33 s
  (build/viewport/rotated-frame-qualified-final.log). The initial batch had one
  intermittent repeated-header pointer failure. That fixture now uses the same
  process-local NativeEvents boundary as other native contracts, with diagnostic
  offset/click counts and unchanged assertions. It then passes ten consecutive
  focused runs (build/viewport/rotated-header-repeat.log), followed by the full
  12/12 run. This is fixture isolation, not a production header behavior change
  or proof of a broader physical-input/per-monitor stress campaign.

Windows is the qualified platform. Standalone Word auto-height, additional input
feature coverage and large-document/physical-device qualification remain open.

Final installed headless layout/PDF/oracle campaign: **49/49**, 22.77 s,
build/layout/rotated-frame-qualified-final.log. No live Word capture overlapped
fixture generation. The seven baseline records retain maximum observed rotated
origin deltas of 25.725 twips horizontally and 18.8 twips vertically; outer row
and downstream page differences are separate and are not bounded by those values.
The final rebuilt producer/offline-oracle pair also passes 2/2.

## Color palette hover, cancellation and Dutch chrome (2026-12-08)

**Follow-up:** the hover conclusion below proved incomplete on actual user mouse
motion. Direct ENTER/LEAVE did not exercise frozen belowmouse during a grab or
overlapping hex borders. See the 0.1.3 routed correction below. Cancellation and
translation evidence remains applicable.

**Reusable component 0.1.2; engine/writer unchanged.** The reported multiple blue
outlines are reproducible as stale rectangular hover ink. An owned native pixel
test sends enter/leave to actual palette tiles and compares their physical RGB
pixels without a full-window repaint. The old painter fails
"Leaving a color swatch retained hover border pixels"
(component build/native/hover-original.log). Clearing the whole rectangular tile
before repaint restores exact original pixels; selected/focused presentation and
RGB values remain independent. Honeycomb bounding boxes overlap, so they retain
their polygon-only path. The Standard editor was visually inspected after the fix.

Ordinary outside presses already have a popup handler and pass a test posting
native Windows mouse messages to the owned parent outside the popup. A second
owned test releases native capture: the old wait loop leaves the palette visible
and requires the failing watchdog's Escape cleanup
(build/native/dismiss-original.log). The corrected bounded loop cancels after a
lost FLTK grab or native Windows capture. Both cases retain color/callback counts,
release grabs and use existing tracked focus/modal/anchor teardown. The test never
moves the physical pointer or sends messages to user windows. This qualifies the
covered Windows cancellation paths, not every external application/OS interaction.

Typelior now translates the component's actual palette/contrast captions, help,
Current/Hue/Hexadecimal/RGB fields, standard-page instruction and hex validation.
The actual Dutch text/highlight popups are opened in the application smoke,
inspected for their captions and closed by synthetic outside presses; the existing
language test still requires unchanged authored snapshot, layout and selection.
A source-ID audit found zero missing current color-picker IDs. No document text,
formatting value, DOCX or recovery schema changes.

Qualification:

- Component source native contracts and example: **2/2**, 1.28 s
  (fltk-colorchooser/build/native/hover-dismiss-qualified-final.log).
- Installed component consumer: **1/1**, 0.85 s, same hover/native-cancel/modal/
  RGB255/hex/anchor-lifetime contracts, no source-target alias
  (fltk-colorchooser/build/consumer/hover-dismiss-qualified.log).
- Relinked Typelior application smoke: **1/1**, 28.21 s, including actual Dutch
  palette controls/outside cancellation and existing font/style/table/dialog work
  (build/Release/color-popup-qualified.log).

No unrelated engine/layout/viewport suite was rerun for this UI-only patch.
Windows/display behavior is qualified; non-Windows capture behavior remains open.

## Actual routed color hover correction (2026-12-08)

**fltk-colorchooser 0.1.3; engine/writer unchanged.** Source inspection of FLTK
1.4.5 Fl::belowmouse confirms that an active grab suppresses its normal leave
dispatch. The component previously retained a hover flag on every entered tile.
Clearing old rectangular stroke pixels alone (0.1.2) could not fix that state bug.
The hexagonal painter additionally left the outer half of a thick old outline.

Palette, Popup (including More colors) and the standard-page private group now
resolve one eligible hover target from coordinates after native dispatch. Empty
gaps, outer bounds and disabled/hidden targets clear the prior hover. The group
erases/repaints a damaged hex region including overlapping neighbors; damage is
bounded to previous/new tile regions, without refreshing the application/document.
Draft selection and native hex focus use the same repaint path. Release/keyboard
callback paths do not revisit a Palette which a host callback may have destroyed.
No public API, font/selection semantics, persistent data or DOCX changes.

The native regression settles mapped-window paint and makes its graphics context
current before captures. It sends WM_MOUSEMOVE only to test-owned HWNDs, visits
all 70 text tiles, 138 Standard samples and 15 highlight tiles, crosses More colors
and outside coordinates, then returns to an empty gap. It requires visible hover
feedback and exact restoration of the original physical RGB bytes, with no full
repaint between visits. Palette values stay unchanged. Current Windows display
scale is 125%; other platforms and a broad DPI/device campaign remain unqualified.

Controlled original-production build (0.1.2, same routed regression) fails all
three routes, not merely a synthetic direct ENTER/LEAVE test. The fixed source
and installed builds restore exact pixels on every route. Proof/logs are local:

- Original failures: fltk-colorchooser/build/native/routed-hover-original.log
  and routed-original-proof/ (before/moving/after PNGs).
- Source contracts/example: **2/2**,
  fltk-colorchooser/build/native/routed-hover-qualified.log.
- Installed exported-target consumer: **1/1**,
  fltk-colorchooser/build/consumer/routed-hover-qualified.log.
- Native proof PNGs: component build/native/proof/, including text/highlight
  and honeycomb before/moving/after. The images were visually inspected.

The source/installed contracts retain outside-click/capture-loss dismissal,
nested modal ordering/restoration, anchor destruction, explicit commit/cancel,
RGB255/hex validation and keyboard coverage. Physical desktop input, user files,
clipboard, preferences and recovery data are untouched by this campaign.

Final relinked Typelior application smoke: **1/1**, 32.85 s
(build/Release/color-routed-hover-qualified.log), including actual Dutch palettes,
outside cancellation, theme/font/style/table dialogs and unchanged document/layout/
selection during presentation-only changes. Component source contracts/example
finish **2/2** in 1.63 s; installed consumer **1/1** in 1.10 s. The component is
commit 9dbae25 (0.1.3). No unrelated engine/layout/viewport suite was rerun.

## DOCX D2 compact non-overflowing auto rows, expanded corpus (2026-12-08)

**Engine SDK 0.22.2; writer 0.3.1 unchanged.** An eligible direct top-aligned
rotated story in one automatic row first tries the largest unwrapped line height
as inline span. Ordinary rotated_paragraphs performs the trial; only an issue-free
result is accepted. Trial geometry/diagnostics stay local. Long/narrow content
falls back to the prior bounded intrinsic frame; minimum/exact heights, spans
and rotated stories with nested grids retain existing behavior. Larger peers
still replace the provisional frame. Shared layout/content-fit/renderer/hit
geometry changes, with no authored value, DOCX feature or checkpoint/API change.

A project-owned synthetic DOCX already captured in Word 16.0.20625 is promoted
to tests/reference/fixtures/rotated-auto-short.docx (no private content or fonts).
Its original input and retained Word PDF hashes were checked. The old installed
engine fails the new 300-twip inline-span assertion
(build/layout/compact-auto-original.log). The correction yields all five actual
Word columns in a native 516-twip row including 108+108 margins. Production
export/reimport retains frames/baselines, with counterclockwise, 1600-twip
minimum/exact and 2400-twip long-text fallback controls. The offline source-hashed
Word verifier checks the compact columns in addition to the prior seven cases.
Both PDF pages were rendered/visually inspected at build/compact-auto-{word,native}.png.
Small border/origin/Tail placement differences remain; full Word fidelity is
not claimed. The broader clipped long/all-rotated policy remains open.

The initial installed headless campaign passes 47/49: the old unwrapped axis
fixture assumes every rotated automatic word has a tall shape, and its dependent
PDF check is skipped. That geometry fixture now authors an explicit minimum
1600-twip row while retaining its full ink/axis/hit assertions. The focused
producer/PDF pair passes **2/2** (build/layout/compact-direction-qualified.log);
no engine change was needed after the other 47 passed. The full log remains at
build/layout/compact-auto-qualified.log.

The first source application campaign passes 39/41; both failures are the same
smoke assertion assuming next visible column begins after LF at byte 6. Current
compact geometry correctly moves to byte 2. UI/installed navigation expectations
now use actual next-column bounds, retaining source-snapshot invariance, reverse
movement and Shift anchor checks. The installed native campaign covers compact
and explicit minimum-height profiles, two windows, both rotations and four zoom
values (800 cycles / 3200 key events). Final results are recorded below.

### Read-only supplied corpus expansion

The new local set has eight DOCX inputs, six adjacent PDFs and two without PDFs.
The book reference PDF contains 309 pages; section/inline-object and other missing
semantics still block strict import, so this is not a successful 309-page engine
performance run. Final local campaign: **1 preserved, 7 unsupported, 0 unexpected
errors**, build/user-docx-2026-12-08/expanded-compact-auto/report.json. The prior
expanded-current control yields the same classification; all eight input hashes
remain unchanged. The admitted current document contains 72 canonical paragraphs,
five tables and three pages with zero layout issues; two semantic reopen cycles,
checkpoint recovery and reopened line geometry are stable. Its neighboring PDF
is older than the resaved input and is not assumed a matched visual oracle.

New inputs expose multiple columns, negative paragraph indents, contextual
spacing and additional inline/section features. Existing fixed negative margins,
sparse rows, conditional table styles, fields/images and other report codes remain
explicit blockers. Some hard profile stops report only the first unrepresentable
feature, so the code list is not an exhaustive feature inventory. Supplied DOCX/
PDF files, filenames and generated reports stay in ignored local test/build folders.
No new admitted XML coverage or increase in the preserved count is claimed.

Final native qualification: installed viewport **12/12**, 15.62 s
(build/viewport/compact-auto-qualified.log), including the expanded 800-cycle
rotation test. Source application failed-smoke pair requalified **2/2**, 77.13 s
(build/Release/compact-auto-native-final.log); the other 39 source tests passed
in the original full 41-test run. This records combined coverage, not an all-green
single full-run log. Final compact/peer producer and offline Word oracle: **2/2**,
1.56 s (build/layout/compact-word-final.log). The compact origin deltas are
retained explicitly: Word-minus-native x -14.64 to -15.17 twips and y -8.8 twips;
matching five column breaks is not exact position agreement.

The producer now emits all eight cases for future optional live captures.
Observation mode requires eight complete records and preserves separate compact
metadata; it was exercised offline using two retained actual Word capture batches
(same Word build, original compact capture timestamp retained). Results are in
build/compact-observation-review/observed.json. No new Word process, external
application, system clipboard or user recovery was used. Windows is qualified;
physical devices/per-monitor DPI, other platforms and general performance remain
separate. No private file or generated Word PDF is checked in.

Engine delivery: 32d6d85 (SDK 0.22.2), with unchanged writer 772e0b0 (0.3.1)
and color chooser 9dbae25 (0.1.3). The separate preview is relinked against the
new engine. Original supplied documents are not packaged with it.


## Formatting marks and signed paragraph indents (2026-12-08)

Windows/MSVC Release, Turjan 0.22.3 and writer 0.4.0. Installed native viewport
campaign: **13/13**, 19.83 s (build/viewport/formatting-marks-qualified.log).
The new public-API consumer qualifies actual marker pixels at 75/100/150 percent,
scroll, independent views, light/dark workspace, selection/caret repaint and
whitespace-only edits/Undo. Source/layout identity, cache bytes and normal raster
output remain unchanged by the toggle. on.png and trailing-spaces.png were
visually inspected. Independent pypdf extraction of normal-output.pdf contains
no pilcrow/cell-end/arrow/dot diagnostic glyphs. No user window, clipboard or
recovery state was used. Full physical input/per-monitor DPI/bidi coverage is not
claimed.

Source application campaign: **40/41** initially, 126.64 s
(build/Release/marks-indents-qualified.log). The remaining paragraph-formatting
fixture still treated a negative left indent as invalid, contrary to the new
signed-indent contract. It now checks negative before-spacing instead, retaining
atomic rejection coverage. The rebuilt focused test passes **1/1**, 0.34 s
(build/Release/marks-indents-formatting-final.log). This is combined 41-test
coverage, not a single all-green full-run log. Both actual GUI smoke cases pass,
including Home/View checks, shared-window preference inheritance and negative cm
entry in the paragraph dialog.

Installed headless layout/PDF: **49/49**, 92.17 s
(build/layout/signed-indents-qualified.log), including signed first/second-line
origins and margin hit-test. Installed strict DOCX/independent package contracts:
**2/2**, 16.65 s (build/docx-io/signed-indents-qualified.log); source counterpart
**2/2**, 9.97 s (build/docx-source/signed-indents-qualified.log). Direct and named
style side indents with alternate XML prefixes export unchanged; malformed and
out-of-range values and negative paragraph spacing still reject. Checkpoint,
Undo and readable/translated diagnostic grouping are covered in the source model
suite. Standalone engine document contracts pass **1/1**, 0.32 s
(turjan-docengine/build/full/signed-indents-qualified.log).

Read-only private campaign:
build/user-docx-2026-12-08/marks-signed-indents/report.json: **1 preserved,
7 unsupported, 0 unexpected errors**, eight unchanged DOCX hashes. The admitted
input retains strict semantic/recovery/reopened geometry checks. Removing the
negative-indent loss does not admit documents with other missing features.
Multiple page text columns, contextual spacing, hyperlinks/endnotes, headers,
numbering and ligature settings remain unsupported in their respective profiles.
The report now provides selected readable Dutch labels with technical codes and
counts. This does not close the all-diagnostics translation gate or claim Word
layout fidelity. No private filename/content/artifact is committed or packaged.


Delivery revisions: engine **59d9943** (0.22.3), writer **05ff4b1** (0.4.0).
The separate preview contains the qualified source application executable;
normal startup/recovery preferences are unchanged apart from formattingMarks.


## Contextual spacing increment: qualification journal (2026-12-09)

Engine 0.23/writer 0.5 rebuild the public paragraph-layout aggregate. Actual source
application/direct-dialog and installed-font UI smoke cases pass **2/2**, 55.37 s
(build/Release/contextual-native.log): the real contextual checkbox, explicit off,
Cancel/Undo and existing formatting/theme/shared-window workflows are exercised.
Standalone engine document contracts pass **1/1**, 0.23 s
(turjan-docengine/build/full/contextual-qualified.log).

The first installed DOCX campaign passes roundtrip, mutation/fuzz and pinned corpus
controls; its new legacy-compatibility probe initially supplies the expected exit
code to the wrong Python helper keyword. The engine correctly reports unsupported
exit 3. Correcting only the probe invocation yields independent contracts **1/1**,
8.02 s (build/docx-io/contextual-contracts-final.log). The initial four-test log is
retained at build/docx-io/contextual-qualified.log: 3/4, 90.36 s. This is combined
coverage, not a single all-green full-run log. Empty/true/0 XML spellings and strict
semantic export/reimport are covered. Enabled legacy allowSpaceOfSameStyleInTable
remains a separately reported loss.

The initial dedicated layout probe fails before spacing assertions because it
requests a bold face while supplying only the regular pinned binding. It must use
a direct tracking change for the same-style/different-appearance test; this fixture
correction and the final geometric evidence are recorded below. An unexecuted or
failed geometry assertion is not a passed Word fidelity claim.

Private read-only campaign build/user-docx-2026-12-09/contextual/report.json:
**1 preserved, 7 unsupported, 0 unexpected errors**, eight unchanged DOCX hashes.
Removing contextual-spacing reports does not eliminate remaining links/endnotes,
header/list/ligature, section/column or table-profile gaps. The admitted case retains
strict two-cycle semantics/recovery/reopened geometry checks. Private inputs,
filenames, reports and Word PDFs remain local/ignored and are not packaged.


### Final contextual geometry and reference evidence

The rotated fixture now measures from the preceding paragraph's last line, since
compact rotated words may wrap into several columns. Its first-line assertion had
incorrectly counted remaining columns as inter-paragraph spacing. The corrected
installed probe passes **1/1**, 0.14 s (build/layout/contextual-qualified.log),
including both one-sided residual directions, split-row paragraph order/gaps/page
counts and nested table/separate-cell boundaries. one-sided.pdf was rendered with
Poppler and visually inspected; pypdf verifies text and embedded font resources.

Final full source suite: **41/41**, 104.23 s
(build/Release/contextual-qualified.log). Installed viewport consumer: **13/13**,
17.94 s (build/viewport/contextual-qualified.log), including the existing marks,
selection, repaint, nested flow, rotations and shared-view contracts.

Initial full installed headless layout/PDF: **48/50**, 92.95 s
(build/layout/contextual-regressions.log). The two failures were retained DOCX
source hashes: export unnecessarily added contextualSpacing=0 at ordinary defaults
and equal inherited values. Reader root materialization also manufactured an
optional false. Export now omits equal/default values while preserving false over
inherited true; reader keeps an unauthored ordinary false absent. No reference
hash/PDF/oracle was modified. Focused contextual/rotated producer+Word oracle
**4/4**, 2.78 s (build/layout/contextual-word-final.log); percent-width producer+
Word oracle **2/2**, 10.30 s (build/layout/contextual-percent-word-final.log).
This covers all 50 cases across the retained campaigns, not one all-green full log.
Final installed strict DOCX/independent package pair: **2/2**, 10.32 s
(build/docx-io/contextual-default-final.log).

After the byte-preservation correction the model DOCX workflow passes, including
ordinary-root absence and explicit false inheritance. One native Open/Undo/Redo
attempt reports a Redo content mismatch (build/Release/contextual-docx-final.log);
a focused repeat immediately passes (contextual-docx-native-recheck.log). The
synthetic failure now prints source text/history labels; 20 serial runs pass in
24.15 s (contextual-docx-native-repeat.log). This does not establish a cause or
claim that an intermittent failure is fixed. Extended repetition is recorded below.

Final eight-file private campaign is at
build/user-docx-2026-12-09/contextual-final/report.json: **1 preserved,
7 unsupported, 0 unexpected errors**, all input hashes unchanged. The counts do
not measure global Word fidelity, and unsupported inputs are not counted as passes.
Windows/synthetic/installed scope only; live Word, every device/DPI/script and
large-document p95 qualification remain open.

Extended native Open/Undo/Redo repetition: **100/100** serial runs, 132.08 s
(build/Release/contextual-docx-native-stress.log), after the 20-run check above.
No recurrence was captured, so the isolated earlier failure remains an open
observation with diagnostic source/history output, not a claimed production fix.

Final source smoke with captures also passes (build/contextual-ui/main.png and
child captures). English and Dutch Paragraph spacing views in light/dark were
visually inspected: the added checkbox fits within the existing compact tab and
uses the shared tri-state/themed control. No capture is checked into source.
Delivery: engine dca47a6 (0.23.0), writer 21b654a (0.5.0).

## Evaluation target: semantic hyperlinks (2026-12-09)

The requested local evaluation document now drives the consolidated ROADMAP.
The read-only inventory is 40 body paragraphs, 2932 body text characters, 12 list
paragraphs, two mail links, one endnote and a default header with two PNG images.
The target is **not yet fully supported**: lists, ligature policy, endnote and
header/inline-image semantics remain required. No adjacent Word PDF is available;
roundtrip evidence does not establish visual equivalence.

Engine 0.24/writer 0.6 add semantic scalar-byte spans, text edit projections and
host-owned activation/context hooks. Conditional recovery v24 retains targets and
tooltips; previous link-free byte profiles remain unchanged. Ctrl+K native drafts,
unlink/Undo, mocked Ctrl-click/readonly activation and replaceable context handlers
are tested without launching a URI or using the system clipboard.

Qualification:

- Engine document contracts **1/1**, 0.16 s
  (turjan-docengine/build/full/hyperlinks-qualified.log).
- Standalone installed-engine writer contracts/example **2/2**, 0.76 s
  (fltk-writer/build/ui-split/hyperlinks-qualified.log).
- Source application/model suite **42/42**, 100.66 s
  (build/Release/hyperlinks-qualified.log).
- Installed strict DOCX, independent ZIP/XML, mutations and pinned corpus **4/4**,
  44.15 s (build/docx-io/hyperlinks-full.log). Cases include styled external mailto,
  internal bookmarks and missing/duplicate/wrong-role/nonexternal relationships.
- Installed viewport/input consumer **14/14**, 22.06 s
  (build/viewport/hyperlinks-qualified.log).
- Installed headless layout/PDF/reference suite **50/50**, 71.48 s
  (build/layout/hyperlinks-qualified.log). This retains existing source-hashed
  Word observations; no new live Word comparison is claimed.

The initial modal test timed out because post-edit selection required still-pending
layout. Fail-fast smoke diagnostics exposed that error; selecting canonical text
directly fixes it. A final focused native probe also exercises a link ending inside
a combining grapheme: **1/1**, 1.30 s
(build/Release/hyperlink-ui-final.log), after the full source run above. This is
combined evidence, not a second full-suite run. Earlier failure logs remain local.
The DOCX-only wrapper now uses the existing test-process NativeEvents boundary;
this isolates physical input but does not prove a cause for the earlier unrelated
intermittent Open/Redo observation.

The first installed viewport build found an obsolete engine header under the old
combined install-paged prefix. Reconfiguration to the separate install-ui writer
and install-full engine packages removes that stale header shadow. The successful
14-test campaign above uses those separate installed packages.

Local build/evaluation-compatibility/hyperlinks-report.json checks both actual mail
targets, tooltips and link text against an explicitly partial saved copy: all equal,
original SHA-256 unchanged. Strict import still exits 3 for the remaining features;
the partial copy is not counted as complete preservation. Private inputs, target
URLs, media, filenames and reports are ignored/local and never published.
General multi-paragraph link creation, rich clipboard and PDF annotations remain
open; the next target slice is actual decimal/bullet list semantics and layout.

Dependency deliveries: engine **5503f86** (0.24.0), writer **77c5805** (0.6.0).


## Single-level decimal/bullet lists: qualification (2026-12-09)

Engine **1d7571f (0.25.0)** and writer **da704f8 (0.7.0)** implement the first
simple-list profile. Chapter/heading hierarchy remains a separate later milestone.
Canonical definitions/membership, source-order counters, split/join/history,
list-aware Enter/Backspace, generated marker runs and conditional recovery v25 are
covered. Host ribbon/menu actions include toggle/remove/restart/continue; native
probes use those actual commands and verify Undo and restored synthetic state.

Final campaigns:

- Source application/model suite **43/43**, 85.61 s
  (build/Release/numbering-final.log).
- Installed layout/PDF/reference suite **51/51**, 67.95 s
  (build/layout/numbering-qualified.log), including the new wrapped, multipage,
  cell-list, marker-hit/caret isolation and strict DOCX reimport probe.
- Installed viewport regressions **14/14**, 15.01 s
  (build/viewport/numbering-qualified.log).
- Installed DOCX roundtrip/independent package/mutations/pinned corpus **4/4**,
  40.41 s (build/docx-io/numbering-final.log).
- Standalone installed-engine writer contracts/example **2/2**, 0.67 s
  (fltk-writer/build/ui-split/numbering-qualified.log); standalone core contracts
  **1/1**, 0.14 s (turjan-docengine/build/full/numbering-qualified.log).

The first source run was **40/43** (numbering-qualified.log): the two full-gallery
smokes tried to open a legitimately responsive-folded Styles group after adding
list controls, and the partial-import probe supplied numId without a numbering
part. The gallery fixture now explicitly establishes expanded geometry; the
partial-file test uses a real unsupported kinsoku property. Missing/duplicate list
package references remain rejection controls. Focused native **3/3**, 53.78 s,
then the full 43-test final run above pass. Initial logs are retained, not counted
as successes. The first independent package probe also needed its expected empty-
numPr diagnostic updated from generic unsupported-property to style-numbering.
The final four-test campaign includes that correction and the omitted-start guard.

Independent XML tests cover used level-zero hybrid definitions, interruptions,
independent restart and startOverride, Symbol-to-Unicode round bullets, malformed
references and unsupported higher levels, roman format, suffix and omitted start.
OOXML's omitted start means zero; this positive-start profile reports that limit
instead of changing it to one. The final guard postdates the full layout campaign;
its final independent package evidence is in numbering-final.log. No reference
hash/PDF/oracle was changed and no new live Word automation is claimed.

Synthetic lists.pdf pages 1/2 were rendered with Poppler and visually inspected.
Counters 9..17, wrapped hanging indentation, continuation without repeated labels
and a table-cell bullet are visible. pypdf independently finds those labels/table
text and per-page font resources. This is native output evidence, not proof of
Word pixel/layout equivalence.

Read-only actual-target check build/evaluation-compatibility/numbering-report.json:
all **12** list paragraphs retain independently resolved labels and all body text
through an explicitly partial saved copy; original SHA-256 unchanged. The partial
copy renders as two pages with zero native layout issues. Strict original import
still reports ligatures, endnote and header; it is **not** counted as admitted.
The full local eight-file campaign (build/user-docx-2026-12-09/numbering/report.json)
is **1 preserved, 7 unsupported, 0 unexpected errors**, with original hashes guarded.
Private files, names, targets, media and reports are never checked in or packaged.

Remaining scope: chapter/style-linked numbering, nondecimal/advanced label formats,
label fonts/RTL/alternative suffixes, advanced tab/large-counter geometry, list-aware
clipboard and host custom starts. Existing plain text copy contains authored text,
not generated labels. Windows/synthetic/installed scope only; broad physical-input,
performance and live Word fidelity gates remain in the consolidated ROADMAP.


## Optional ligature policy: qualification (2026-12-09)

SDK 0.26 / writer 0.8 retain canonical inheritance and explicit None for all 16
standard/contextual/historical/discretionary combinations. Native Font/Advanced
accept/Cancel/None/Undo, resolved style edits, mixed selection, typing, malformed
recovery and strict DOCX are covered. Independent XML probes cover all tokens,
namespace aliases, missing/duplicate values, unknown modes and extra attributes.
An empty legacy-default reset above an explicit base reports loss as intended.

Final campaigns:

- Source application/model **44/44**, 96.56 s (build/Release/ligatures-qualified.log).
- Installed layout/PDF/reference **53/53**, 69.62 s
  (build/layout/ligatures-qualified.log), including generated font setup and all
  16 feature masks, tracking suppression, absent features, combining graphemes,
  wrap/caret/hit/selection and strict DOCX geometry preservation.
- Installed viewport **14/14**, 27.59 s (build/viewport/ligatures-qualified.log).
- Installed DOCX roundtrip/package/mutations/pinned corpus **4/4**, 47.64 s
  (build/docx-io/ligatures-qualified.log).
- Standalone installed-engine writer **2/2**, 1.06 s
  (fltk-writer/build/ui-split/ligatures-qualified.log); standalone core **1/1**,
  0.28 s (turjan-docengine/build/full/ligatures-qualified.log).

Poppler-rendered ligatures.pdf page 1 was visually inspected. The deliberately
mechanical renamed GSUB fixture distinguishes features through cloned outlines;
this is routing/geometry evidence, not a typographic beauty or Word parity claim.
pypdf verifies all four logical paragraph texts after Unicode compatibility
normalization (fi/fl ligature codepoints) and both embedded font subsets. FontTools
is optional test tooling only; the original font hash and notices are retained.

The local actual-target report build/evaluation-compatibility/ligatures-report.json
finds standardContextual in the explicitly partial saved copy, with original
SHA-256 unchanged. Strict import still exits 3 for header and endnote; the ligature
diagnostic is removed. Fresh read-only eight-file campaign
build/user-docx-2026-12-09/ligatures/report.json remains **1 preserved, 7 unsupported,
0 unexpected errors**. Private content/media/paths/reports are ignored, never
committed. No new live Word reference or broader OpenType completion is claimed.

Dependency deliveries: engine **a358844 (0.26.0)**, writer **77e54ff (0.8.0)**.


## Distinct endnote ownership prerequisite (2026-12-09)

SDK 0.27 / writer 0.9 append distinct endnote object/story kinds and preserve old
values. Existing Edit primitives, collapsed reference maps, ownership-closure
deletion, tracked ranges and history are reused. Conditional recovery v27 enables
only the new enum values; plain and legacy footnote documents retain v1 bytes.

Qualification:

- Standalone engine **1/1**, 0.43 s (turjan-docengine/build/full/endnotes-qualified.log).
- Installed-engine writer contracts/example **2/2**, 1.80 s
  (fltk-writer/build/ui-split/endnotes-qualified.log).
- Initial complete source campaign **44/45**, 163.98 s
  (build/Release/endnotes-qualified.log). The new test incorrectly tried to use
  TextEditor to select a note story, which its existing contract intentionally
  rejects. Production behavior was not relaxed to bypass that boundary.
- Corrected ownership-scope probe **1/1**, 0.43 s
  (build/Release/endnotes-focused.log): explicitly checks TextEditor rejection,
  uses public atomic Edit primitives to edit note text, and adds a legacy footnote
  exact-byte recovery control. The other 44 initial tests passed; the complete
  45-test suite was not repeated after this test-only correction.

The new probe covers independent footnote/endnote ownership, body reference shifts,
separate note text, object/table closure deletion, exact live-range/identity Undo,
v27 roundtrip, downgraded/truncated payload rejection, mismatched note roles,
cycles, rejected floating placement and conservative strict-DOCX loss reporting.
No numbering/layout/native note-context or DOCX endnote admission is claimed.
Those remain separate D8 gates, including an atomic source-addressable reference
contract before generated marker paint. No new private input/content was committed;
the actual evaluation source SHA-256 is still unchanged. The importer was not
changed by this ownership slice, so the prior private corpus boundary remains.

Preview audit caught a stale executable at the conventional Release/Release path.
The erroneous preview-de861e7 copy was withdrawn before delivery. Actual CTest/
MSBuild metadata resolve build/Release/table-spans/typelior.exe; the new preview
copies this qualified file and verifies identical SHA-256. Build output included
existing MSBuild intermediate-directory and C4456 warnings; no clean-machine or
warning-free qualification is claimed. The broader ligature evidence remains in
its separate section above; no new live Word/PDF fidelity claim is added.

Installed viewport regressions **14/14**, 30.88 s
(build/viewport/endnotes-qualified.log), rebuilt against installed engine 0.27 /
writer 0.9. Dependency deliveries: engine **21ad1ca**, writer **057681b**.


## Source-addressable note references (2026-12-09)

SDK 0.28 / writer 0.10 provide owned U+FFFC note atoms with ordinary UTF-8 source
positions. A matching explicit object flag and exclusive after-affinity bookmark
are required; literal replacement characters do not create ownership. Source erase
and explicit object removal use the canonical note closure/history. Conditional v28
persists unique managed note IDs; older profiles/SQLite remain unchanged.

Final Windows qualification:

- Complete source application/model suite **46/46**, 106.57 s
  (build/Release/note-references-qualified.log).
- Focused model **1/1**, 0.39 s
  (build/Release/note-references-focused-final.log).
- Installed public core/layout consumer **1/1**, 0.19 s
  (build/layout/note-references-boundary.log): source sides, deletion/Undo/Redo,
  a late note-content range and conservative note-layout rejection between
  successful ordinary layout controls using the pinned font. The other layout
  executables were not rerun or counted as new SDK 0.28 evidence.
- Rebuilt installed viewport suite **14/14**, 16.85 s
  (build/viewport/note-references-qualified.log).
- Installed DOCX roundtrip/independent packages/mutations/pinned corpus **4/4**,
  77.92 s (build/docx-io/note-references-qualified.log).
- Standalone installed-engine writer contracts/example **2/2**, 0.68 s
  (fltk-writer/build/ui-split/note-references-qualified.log).
- Standalone engine **1/1**, 0.21 s
  (turjan-docengine/build/full/note-references-final.log).

The initial focused model failed at the common-story selection endpoint validator,
which still used untailored Unicode boundaries near Prepend/Extend neighbors
(build/Release/note-references-focused.log). Production selection validation now
shares editing_boundaries with editor motion/normalization. A newly unused local
was removed; local anchor-ID sets avoid quadratic lookup in the boundary/erase
selection scans. Final focused/full runs above use the corrected production code.
Existing source-build intermediate-directory and legacy test warnings remain;
no warning-free/clean-machine qualification is claimed.

The source probe covers two independent editors and note-content live ranges,
Shift/ordinary motion, both deletion keys, replacement, explicit removal, adjacent
notes, mixed Ctrl+A and nested cell clearing, exact Undo, immutable readers,
left/right insertion, split/join and UTF-8 case maps. Prepend/Extend tailoring is
separate from unchanged Unicode segmentation of plain/literal text. Malformed slot/
anchor roles, partial scalar erasure, aborted allocation, caller-name collisions,
downgraded/truncated/duplicate/unknown v28 data and literal-copy behavior are covered.

Plain copying retains only U+FFFC, without cloning note body/appearance/reference
metadata. Rich note clipboard remains open. Actual note numbering/layout/PDF,
native note contexts and DOCX admission remain explicitly unsupported; strict DOCX
export and installed layout negative controls keep those boundaries enforced.
No private source content/media was published, no private-corpus preservation score
was refreshed, and no new actual-input or live Word/PDF parity is claimed. The
next D8 work is reference numbering/appearance and retained inline/note flow geometry.

Dependency deliveries: engine **e1b8371 (0.28.0)**, writer **01bd29d (0.10.0)**.


## Note numbering / reference policy (2026-12-09)

SDK 0.29 / writer 0.11 add canonical NoteSettings and the installed core notes.h
projector. Independent foot/end counters follow body/nested-table source order,
with decimal/lower-Roman/upper-Roman strings and effective source reference styles.
Page restarts require a complete current primary-reference context. Single-section
restart preserves intent within the existing one-section model. Secondary-story
notes remain explicit unsupported_story values. Actual note geometry is still gated.

New references receive superscript source spans. Typing/replacement selects ordinary
surrounding appearance unless a pending typing style was explicitly set. An added
mixed Ctrl+A regression failed before correction (note-policy-block-repro.log):
structural selection returned early with marker superscript. It now resolves its
first source interval through the same insertion-style path. The corrected focused
probe passes **1/1**, 0.33 s (build/Release/note-policy-block-fixed.log), including
note/table ownership cleanup and normal replacement script.

Windows campaigns:

- Initial source suite **47/47**, 164.32 s
  (build/Release/note-policy-qualified.log). This predates the additional mixed
  Ctrl+A regression/correction and is not final-code evidence for that path.
- Final rebuilt source suite **45/47**, 429.47 s
  (build/Release/note-policy-final.log). All headless/model/recovery/package checks,
  including note numbering/reference tests, pass. application-smoke and
  system-font-ui hit their existing 90-second budgets. An isolated retry without
  concurrent builds also timed out **0/2**, 180.78 s
  (build/Release/note-policy-ui-retry.log). The full UI campaign is NOT green.
  The machine reported 99% total CPU during qualification; this observation does
  not prove the timeouts are unrelated to the change. No timeout was increased and
  no incomplete probe is counted as passing. Native dialog timing remains open.
- Rebuilt installed viewport suite **14/14**, 107.44 s
  (build/viewport/note-policy-qualified.log): all existing native input/repaint,
  selection, tables, formatting marks and independent ordinary PDF checks pass.
- Installed public core/layout boundary **1/1**, 0.26 s
  (build/layout/note-policy-qualified.log): installed numbering defaults, upper-Roman
  start, superscript, source sides/deletion/history and strict negative note layout.
  Other layout executables were not rerun or counted as new SDK 0.29 evidence.
- Installed writer contracts/example **2/2**, 5.19 s
  (fltk-writer/build/ui-split/note-policy-qualified.log).
- Standalone engine **1/1**, 0.25 s
  (turjan-docengine/build/full/note-policy-final.log).
- Installed DOCX roundtrip/independent packages/mutations/pinned corpus **4/4**,
  132.61 s (build/docx-io/note-policy-qualified.log). This campaign predates only
  the TextEditor structural-selection correction; the DOCX policy mapper did not
  change afterwards. Related settings parts, single-section overrides, exact
  namespaces, duplicates, malformed/unsupported policies and independent saved XML
  are covered. Actual note references remain a negative admission control.

Conditional checkpoint v29 retains nondefault policy and source reference appearance;
ordinary default profiles keep former bytes/versions. SQLite schema is unchanged.
Tests cover immutable readers, settings no-op/Undo, deletion renumbering, combined
reference/policy recovery, malformed payloads and incomplete/stale page contexts.
No runtime dependency or native widget is added. Existing MSBuild intermediate-
directory and legacy test warnings remain; no warning-free/clean-machine or broad
performance qualification is claimed.

This completes D8's bounded numbering/reference-policy slice, not physical note
pagination, note-body marker/separator mapping, native note contexts, rich clipboard
or strict note-part import/export. No private source content/media was published,
no private corpus admission score was refreshed, and no new actual-input or live
Word/PDF note fidelity is claimed. Next work is shared reference/note-flow geometry.

Dependency deliveries: engine **b358d56 (0.29.0)**, writer **66ac1b0 (0.11.0)**.


## Shared managed endnote geometry (2026-12-10)

SDK 0.30 / writer 0.12 reuse original paragraph stories and source-order note labels
for the bounded managed endnote profile. Generated reference text occupies the
canonical U+FFFC atom, with two source sides/one selection cluster. Prefixes and
default separator geometry never become source text or new paragraph IDs. Note
story owners survive ordinary line/page flow and independent editing/history.
Footnotes, page counters, bidi/hidden/legacy/secondary markers, note tables and
other objects remain explicit limits. Actual DOCX note parts stay unadmitted.

Final Windows qualification, using rebuilt source and installed consumers:

- Complete source application/model suite **47/47**, 70.23 s
  (build/Release/endnote-flow-qualified.log). The former application-smoke and
  system-font-ui timing failures do not recur: 17.82 s / 21.98 s under the unchanged
  90-second budgets. No root cause or performance-fix claim is inferred from this
  fresh passing run. Native campaigns ran serially without concurrent compilation.
- Installed layout/renderer suite **56/56**, 86.93 s
  (build/layout/endnote-flow-qualified.log), including existing table/font/bidi/
  pagination and frozen Word reference gates. New installed endnote boundary,
  geometry and independent PDF checks pass. The synthetic PDF has six pages;
  Poppler/pypdf verify exact note/reference text order, ToUnicode and embedded fonts,
  three-pixel ink bounds and bidirectional ink coverage against retained Cairo
  images. All six pages have zero unmatched ink at the declared tolerance. First
  and final rendered pages were visually inspected. This is cross-renderer proof,
  not a new Word endnote comparison.
- Installed viewport/native suite **15/15**, 17.25 s
  (build/viewport/endnote-flow-qualified.log), including the new two-window note
  input probe (0.40 s): real canvas hits, local Ctrl+A/Home/End/Down, independent
  typing/Undo, pointer story guards, replaceable context and reference deletion/
  Undo with the other view's live selection. Test-owned windows/synthetic events
  do not use the OS clipboard or control an external app.
- Installed DOCX roundtrip/packages/mutations/pinned corpus **4/4**, 59.51 s
  (build/docx-io/endnote-flow-qualified.log). Strict actual-note admission/export
  negative controls remain active; settings support is not note-part support.
- Installed-engine writer contracts/example **2/2**, 0.76 s
  (fltk-writer/build/ui-split/endnote-flow-qualified.log).
- Standalone engine **1/1**, 0.23 s
  (turjan-docengine/build/full/endnote-flow-qualified.log).

The new synthetic cases cover long-note pagination/continuation rules, exact owned
source sides for multi-glyph Roman labels, preceding-word attachment, combining
neighbors, nested/rotated/repeated-header cell references, intrinsic widths, empty
notes and feasible keep-lines with no orphan separator. A spacing regression guards
against applying paragraph leading twice through prefix measurement. Literal source
and frozen readers remain unchanged; ordinary body geometry is rechecked after
reference removal. Hidden references, page counters and note tables reject.

Initial focused runs exposed an old assumption that every non-body line was a
cell (unordered-map clipping failure), then a native Ctrl+A path still selecting
the entire body. Real story kinds now govern clipping and active notes use local
selection/navigation. Visual QA also caught a collapsed trailing space in generated
prefix measurement; it now uses a nonbreaking gap. The independent extractor's
phrase counter was corrected to normalize page/line whitespace. Original failures
remain in endnote-flow-focused.log, endnote-flow-focused-fixed.log and
endnote-input-focused.log; final full runs above use the corrections.

No authored field, checkpoint version or SQLite schema was added. Conditional
v27-v29 restore ownership, source atoms and policy; all note geometry is derived.
Adjacent source designs, installed API contracts and ADR 106 document ownership,
flow and limits. Existing MSBuild intermediate-directory warnings remain; this
is not a warning-free, clean-machine or non-Windows qualification. No private input
content/media was committed, no actual-document admission score was refreshed,
and no live Word automation was used. Next D8 work is strict note-part mapping;
footnote page reservation and authored marker/separator fidelity remain open.

Dependency deliveries: engine **51bc86b (0.30.0)**, writer **b4958b3 (0.12.0)**.

## Shared managed footnote allocation (2026-12-10)

At Hans's request this D8 increment includes footnotes alongside endnotes. SDK 0.31
/ writer 0.13 reuse canonical note stories/labels, shared paragraph shaping and
retained glyphs. A private job-local FootnoteFlow reserves footer height before
main-text placement. Short feasible notes stay with references, long notes continue
in source order, and page-bottom/beneath-text settings have physical effects.
Impossible co-located starts defer later notes rather than losing/reordering text.
Joint paragraph keep/header/data/whole-table trials include footer costs. Repeated
headers never clone note bodies. Reference-bearing table bands stay intact;
oversized bands reject. Long carry drains before table or endnote continuation.

Focused installed cases cover edits/Undo, immutable readers, real story/caret IDs,
unique source lines, overlap/page bounds, mixed note kinds, repeated headers and
impossible geometry/counters. A keep-with-next fixture first reproduced a stranded
heading (footnote-keeps-repro.log); joint reservations and locked allocation fix it.
The focused PDF initially rejected an interrupted repeated phrase: physical PDF
reading order interleaves main text between footer continuations. The oracle now
counts all 180 occurrences of each retained/footnote/words token independently;
font, ToUnicode, note order and full-page ink checks remain unchanged. The original
failure is retained in footnote-focused-fixed.log; footnote-pdf-qualified.log passes
2/2 (10.24 s), and the later adjacent-reference fixture passes (0.82 s).

The synthetic footnote PDF spans ten pages. Independent Poppler/pypdf checks find
both body reference/prefix pairs, exactly one body per note and all note tokens.
Embedded fonts/ToUnicode are checked. Retained Cairo and independent Poppler images
match within the existing three-pixel/3% ink allowance; maximum unmatched ink is
0.276%. First, continuation and final pages were visually inspected. This is
cross-renderer evidence, not a live Word comparison or DOCX note-part admission.

Installed DOCX roundtrip/packages/mutations/pinned corpus pass **4/4**, 90.77 s
(build/docx-io/footnote-flow-qualified.log). Standalone engine passes **1/1**, 0.49 s
(turjan-docengine/build/full/footnote-flow-qualified.log). Native focused two-view
endnote/footnote input passes **2/2**, 1.39 s, using synthetic process-local events.

Final complete campaigns after rebuilding source and installed consumers:

- Application/model **47/47**, 140.68 s (build/Release/footnote-flow-qualified.log).
  Application-smoke and system-font-ui pass in 48.36 / 45.34 s under unchanged
  90-second budgets. No timing/root-cause fix or warning-free build is inferred.
- Layout/renderer **58/58**, 209.71 s (build/layout/footnote-flow-qualified.log),
  including the new footnote geometry/PDF cases, existing font/bidi/table/row-split
  coverage and frozen Word reference gates. This campaign overlapped source
  compilation initially; those timings are not performance benchmarks.
- Native viewport **16/16**, 24.06 s (build/viewport/footnote-flow-qualified.log),
  with endnote/footnote input at 0.65 / 0.71 s. Native campaigns ran serially after
  compilation, without OS clipboard or external application control.
- Installed writer contracts/example **2/2**, 1.31 s
  (fltk-writer/build/ui-split/footnote-flow-qualified.log).

Together with DOCX and standalone core above, all **128** full-suite tests pass.
Only public header comments/documentation changed after the production build;
the new preview uses the tested executable from the generated Release OutDir.

No authored property, public aggregate, checkpoint version, SQLite schema, runtime
dependency or widget is added. Recovery remains conditional v27-v29. Actual DOCX
footnote/endnote parts, authored marker/separator fidelity and insertion/return UI
are the next joint file/workflow gates. Page counters, explicit footnote page breaks,
bidi/hidden/legacy/secondary markers, note tables, rich clipboard and reference-row
continuation remain open. No private inputs/media/reports were committed, no new
private-corpus admission score was produced and no user window/clipboard was used.
Windows qualification does not imply other platforms, clean-machine delivery or
whole-processor performance. Existing MSBuild intermediate-directory warnings remain.

Dependency deliveries: engine **18a868f (0.31.0)**, writer **065cf72 (0.13.0)**.

## Managed DOCX footnote/endnote parts (2026-12-10)

SDK 0.32 / writer 0.14 reuse canonical source atoms and owned paragraph stories for
actual note parts. Related paths/content types, separate per-kind IDs and leading
marker runs resolve privately; per-part bookmarks/links cannot alias main IDs.
Optional resolved NoteMarker style/gap is authored state, edited atomically and
persisted through conditional v30. Standard initial/continuation rules and matching
document-wide selectors export. Internal ownership bookmarks are excluded. Context
menus offer outbound/return navigation; marker-only font faces enter shared resources.

Windows source/installed qualification:

- Installed DOCX suite **5/5**, 71.59 s (build/docx-io/notes-qualified.log): ordinary
  roundtrip/packages, new independent notes, mutations and pinned corpus. Expanded
  namespace/ID/selector/boolean controls pass 1/1, 2.69 s. A stronger export-selector
  oracle then exposed missing default rule selectors (notes-selector-repro.log,
  0/1). Used kinds now emit -1/0 selectors even with default policy; final independent
  note packages pass **1/1**, 4.18 s (notes-final-qualified.log). Note-free output is
  unaffected. Custom rule stories/marks, missing own markers and unreferenced normal
  bodies remain unsupported; malformed references/targets/IDs reject.
- Installed layout/PDF **58/58**, 149.15 s (build/layout/notes-qualified.log), including
  long-note DOCX reopen pagination and existing table/font/bidi/Word gates. After
  the selector correction, the affected installed endnote roundtrip consumer was
  relinked and passes **1/1**, 0.63 s (notes-final-qualified.log). Rendering code and
  ordinary flow did not change; these runs overlap compilation and are not latency
  benchmarks or a new live Word note comparison.
- Complete source campaign **46/47**, 130.95 s
  (build/Release/notes-final-qualified.log). The sole failure was a former negative
  test asserting that managed note DOCX must reject. It now verifies real owned
  bodies/source atoms and that literal U+FFFC never acquires note ownership; the
  rebuilt affected test passes **1/1**, 0.25 s (notes-reference-qualified.log).
  All other source tests, including marker v30/no-op/Undo and marker-only OS-font
  rendering, pass. Application-smoke/system-font-ui pass 53.12/42.23 s under unchanged
  90-second budgets. An earlier source run was explicitly interrupted after code
  review found temporary-vector iterators in the new font test; it was corrected
  and rebuilt before this campaign. No production timing/root-cause fix is claimed.
- Installed viewport/native **16/16**, 16.33 s (build/viewport/notes-qualified.log).
  Both note fixtures then gained real DOCX export/import before native input;
  rebuilt affected modes pass **2/2**, 0.84 s (notes-imported-qualified.log). They
  verify owned note navigation, local selection/typing, shared Undo, replaceable
  context identity and independent views after importing fresh note IDs. Events
  remain process-local, serial and bounded, with no user app/OS clipboard control.
- Installed writer contracts/example **2/2**, 0.77 s
  (fltk-writer/build/ui-split/notes-qualified.log); standalone engine **1/1**, 0.20 s
  (turjan-docengine/build/full/notes-qualified.log). Static consumers rebuild for
  enlarged AnchoredObject; no optional runtime library is added to the widget.

Those initial complete/focused runs preceded the final complete source campaign
below. No failed assertion or interrupted run is hidden by follow-up evidence.

The original local evaluation file is still read-only and has its original hash.
A fresh strict inspection now reports only the header reference, with no endnote
unsupported diagnostic. In an ignored diagnostic derivative, only that header
reference was removed to isolate note coverage. Two strict cycles retain all 2932
main-text and 38 endnote characters. The existing headless renderer passes v30
encode/decode byte equality and produces two pages/41 paragraphs/zero layout issues.
Its saved DOCX reopens with exact retained line geometry and exact independent
100-DPI Poppler page pixels; extracted note text appears once. Both pages were
visually inspected with the PDF workflow. Private reports/artifacts remain only in
build/evaluation-compatibility/notes-report.json and notes-render-*; none are checked
in. This does not admit/preserve the original header or prove Word visual parity.

Custom separator stories/marks, note tables, full linked character-style identity,
page-counter/bidi/legacy layout, rich clipboard and insertion UI remain open. Named
character appearance is still flattened with information, not preserved style links.
SQLite/schema and old conditional v1-v29 byte profiles remain unchanged. Existing
MSBuild intermediate-directory/legacy test warnings remain; this is not clean-machine,
non-Windows or full-processor performance qualification. No private content/media,
user window, external URL fetch or Word automation was used in published tests.

Final validation also applies canonical UTF-8/NUL/CR checks to marker-only font
names, both before atomic assignment and for untrusted recovered structure.
Invalid-name/no-publication controls were added to the marker model test. The
rebuilt full application/model suite passes **47/47**, 112.37 s
(build/Release/notes-release-qualified.log); smoke/system-font-ui pass 37.33/39.43 s
under unchanged limits. Rebuilt standalone core passes **1/1**, 0.20 s
(turjan-docengine/build/full/notes-final-qualified.log), and the freshly relinked
installed note-package consumer passes **1/1**, 2.67 s
(build/docx-io/notes-utf8-qualified.log). Thus all **129** current suite contracts
have passing qualification, with the final complete source run replacing the
earlier 46/47 result. Remaining profile and actual-header limits above still apply.

Dependency deliveries: engine **981e7d8 (0.32.0)**, writer **fcce179 (0.14.0)**.

## Host note-formatting context regression (2026-12-10)

The user reported Unsupported formatting story on entering a rendered note.
Typelior paragraph_targets still admitted only body/cell stories; status/ribbon
format_values used that guard even though the engine/widget accepted independent
note text. Thus the preceding standalone imported-note input probes missed this
actual host path. The earlier broad editing claim needs this additional coverage.

New headless and real Application DOCX probes both reproduce the exact error with
the original guard: **0/2**, 5.73 s
(build/Release/note-formatting-repro.log). Admitting only the additional footnote/
endnote kinds fixes both: **2/2**, 4.80 s (note-formatting-focused.log). Cross-story/
cell/table rejection, scalar endpoints, half-open/reversed ranges and existing page-
break limits stay unchanged. No source text, marker or layout authority changes.

The host test imports both kinds through real DOCX parts, invokes the registered
selection callback/ribbon/status path and exercises native Ctrl+A, character bold,
paragraph alignment, Undo/Redo, typing and native Enter/Undo. Save As/reopen verifies
note text and both formatting scopes; main text/style is retained. The strengthened
Ctrl+A case also runs in application-smoke and the standalone native DOCX test.
All fixtures/windows are synthetic and isolated; no private input, user preferences,
external application or OS clipboard is used. Documentation now distinguishes
standalone writer coverage from complete application integration.

Final rebuilt source application/model suite passes **47/47**, 109.71 s
(build/Release/note-formatting-qualified.log). Application-smoke and native DOCX
include the strengthened imported-note keyboard/ribbon probe and pass 39.80/2.79 s;
system-font-ui passes 38.28 s. Existing timeouts remain unchanged. Other component
suites were not repeated because this fix changes only host story admission and
host regression coverage; SDK 0.32 / writer 0.14 are unchanged. No general Word,
platform, custom-profile or performance qualification is added.


## Complete default-header/image document route (2026-12-10)

SDK 0.33 / writer 0.15 implement the concrete target's default repeating header and
inline images, without removing its header reference or using a lossy input.
DocumentState owns one independently editable header story/distance; each picture
owns an exclusive U+FFFC atom, immutable RGBA pixels and accessibility metadata.
Existing source editing/history and part-local OPC conversion are reused. Center/
right header-style tab policy survives inheritance and conditional recovery v31.
No SQLite schema changes. Historical v1-v30 profiles remain conditional/unchanged.

The source contains 40 body paragraphs/2932 characters, two header paragraphs/82
characters, one normal endnote/38 characters, twelve list paragraphs, two mail links
and two pictures. One PNG-named resource contains JPEG bytes. Import recognizes its
signature and reports the normalization as information, not an omitted picture.
PNG matches an independent decoder exactly; the initial JPEG decoding differs
from Pillow by at most 2/255 per RGB channel, alpha unchanged. Subsequent saves
preserve decoded pixels exactly and export lossless PNG. Original compressed JPEG
bytes/names, sub-twip EMU remainders and unmodeled proofing/character-style identity
are not promised as a byte-preserving Word package.

The untouched original strictly imports without an unsupported issue/loss approval.
Independent ZIP/XML checks preserve every body/header/note paragraph and character,
list membership, note reference, and visible hyperlink text/target association over
two saves. Relationship ordering changes harmlessly; association checks resolve IDs
rather than comparing relationship array order. An isolated optional --edit render
route appends/bolds text in body/header/note and changes both image widths, then
checks atomic Undo/Redo. Both original and edited routes pass v31 byte roundtrip
and two subsequent strict saves/reopens. Retained geometry and independent 100-DPI
Poppler pixels match exactly between cycles. Each render is two pages with zero
layout issues; pypdf sees two embedded images on each page. Both pages were visually
inspected: logos/header, list text, links and endnote are present without clipping
or header/body overlap. The original source SHA256 remains unchanged.

Private inputs, source names/text/URLs/media and rendered artifacts remain only in
the ignored build/evaluation-compatibility directory (full-final-*, full-index-*,
full-final-report.json). No private fixture is committed. A final job-local image
index removes a per-grapheme registry scan; original/edited geometry, checkpoint
and DOCX bytes remain exactly identical after that optimization. No large-document
performance claim is inferred from this targeted indexing change.

Committed independent tests cover relocated/arbitrarily prefixed header/body image
parts, part-local relationship IDs shared across parts, actual RGBA pixels and alpha,
PNG/JPEG decoding (including a synthetic JPEG with a PNG name), standard DrawingML,
aligned tab stops and two strict cycles. Missing/corrupt pixels, invalid resource
MIME/type, duplicate/external/traversal edges and unsupported crop/rotation/floating/
first-page profiles fail or report explicitly. Renderer contracts sample RGB corner
colors/transparency, test repeated header/body bounds, long footnote continuation
under a tall header and valid short header-free pages.

Native header-input uses only test-owned windows and local event injection: physical
pointer hits at multiple zooms, vertical/Home/End/local Ctrl+A, image removal/Undo,
Enter/Undo and editing from a second shared view. The actual Application DOCX probe
adds imported-header selection/ribbon/status callbacks, Bold/alignment, typing and
Enter/Undo, checks body isolation, then saves/reopens with both image owners. The
existing note host probe and document/table selection suites remain enabled.

Initial qualification corrections are retained in logs: the empty-drawing negative
fixture still rejected with exit 3 but its code became the more specific
floating-picture, so its obsolete inline-feature expectation was updated. The first
new host fixture compared its helper's separator-terminated flattened body against
an unterminated literal; the oracle now compares the loaded immutable body's own
flattened value. The corrected host probe passes. No timeouts were increased.

Release qualification on Windows: **132/132** current CTest contracts qualified.

| Suite | Passed | Time | Ignored evidence log |
|---|---:|---:|---|
| Rebuilt source application/model/recovery | 47/47 | 97.87 s | build/Release/header-release-qualified.log |
| Installed layout/renderer/DOCX consumer | 59/59 | 95.74 s | build/layout/header-release-qualified.log |
| Installed native two-view/input consumer | 17/17 | 19.70 s | build/viewport/header-release-qualified.log |
| Independent DOCX/hostile corpus | 6/6 | 92.85 s | build/docx-io/header-release-qualified.log |
| Writer contracts/example | 2/2 | 0.84 s | fltk-writer/build/header-qualified.log |
| Standalone core contracts | 1/1 | 0.21 s | turjan-docengine/build/header-qualified.log |

A final import guard caps aggregate decoded RGBA at 64 MiB (including repeated
resource uses), independent of compressed OPC sizes; a highly compressible large
grayscale fixture hits the exact budget rejection. After relinking the optional
DOCX/application targets, the strengthened independent header/picture contract is
**1/1**, 2.43 s (header-budget-qualified.log), and the actual host DOCX/native route
is **1/1**, 2.41 s (header-budget-native-qualified.log). Other passed geometry/core
contracts are unaffected by this import-only guard. No test timeout changed.
The existing Word baselines remain useful regression tests; no adjacent Word PDF
for this actual target is supplied. Therefore exact Word visual equivalence,
first/even/multiple-section variants, arbitrary image effects/formats, full image
insertion/properties/rich clipboard, non-Windows and clean-machine distribution
remain unqualified. The concrete strict file/edit gate is closed; its separate
actual-Word comparison remains unchecked in ROADMAP.


Dependency delivery for the complete default-header/image gate: engine **a5eb0bc (0.33.0)** and writer **294bdeb (0.15.0)**. Both are committed/pushed before the Typelior consumer delivery. No original private input, media, PDF or recovery artifact is checked in.


## Seven-page memo compatibility gate (2026-12-11)

Turjan++ 0.34 and writer 0.16 qualify the supplied private horizontal memo profile.
The original DOCX and its adjacent Word PDF remain read-only and untracked. Source
SHA256 is 5e98f5d119ebc1a0f37419b4e14cb5b46bb0a6bc36a530c5747111047023e893;
reference PDF SHA256 is 52edbca07a24ed3149fd85e82ce90affb628ded00ea9d074b432ef299b235d41.
No source filename, text, URL, image, rendered page or recovery artifact is committed.

The complete original imports through the normal strict DOCX path, without loss
approval or a reduced body-only derivative. Informational normalizations on the
original are distinct from omitted content; saved exports reimport with no notices.
The canonical graph contains 218 paragraphs across stories, 11 body tables, 12
header-owned page-relative text frames, three inline PNG resources and one inline
structured OMML equation. First/default headers remain distinct. Heading numbering
is style-bound and hierarchical; ordinary bullets, discretionary hyphens, table
style defaults, PAGE/NUMPAGES, a custom string property field and a static date
control remain authored model data. AlternateContent fallbacks are not duplicated.

Independent ZIP/XML/Pillow checks compare selected source text, math text, tabs,
soft hyphens and caches across body and both headers, plus every table/frame and
all three decoded RGBA image resources. Visible source content and decoded pixels
are preserved exactly. This does not promise original OPC bytes, relationship
ordering, compressed images or unmodeled nonvisual Word metadata.

Both unmodified and edited workflows render seven pages with zero layout issues.
Each workflow passes checkpoint v32 byte roundtrip and two additional strict DOCX
save/reopen cycles with exactly equal retained geometry within its own route.
The edit route changes body, header/frame and a table cell, updates image sizes,
formats text and exercises Undo/Redo. Original source hash remains unchanged.
Evidence stays in ignored build/review-compatibility: final-full-1..3,
final-edited-1..3, final-evidence.json, source-text-preservation.json and
semantic-inventory-7.json. The latter is the earlier inventory snapshot; the final
cycle/native conclusions are in final-evidence.json and the logs below.
Full geometry SHA256 is 3fc1b4a8063b395974f2da83a84234b4a82e404ccf85dedc41be100b4e2a5fca;
edited geometry is 85eb9421b2002ac95f19b3a0cb48733533c15ebf12b4ba695e3924794817377a.

All seven supplied Word PDF pages and native rendered pages were visually inspected
using Poppler, including enlarged first-page branding, subsequent headers, tables,
sidebars, generated page fields and the equation. Pagination and table page choices
agree. Small leading, wrapping, border and final reference-table position differences
remain; this is not pixel-identical Word output. The previous evaluation target
still renders two pages/43 canonical paragraphs/zero layout issues in ignored
build/evaluation-compatibility/review-regression-final.

Windows/MSVC Release: **135/135 CTest entries passed**, across these independent
consumer configurations. Tests are serial; compilation is complete before native
windows run. No timeout or global user preference was changed.

| Suite | Passed | Time | Ignored evidence log |
|---|---:|---:|---|
| Source application/model/recovery | 49/49 | 76.80 s | build/Release/review-complete-qualified.log |
| Installed layout/renderer | 59/59 | 97.40 s | build/layout/review-complete-qualified.log |
| Installed native two-view/input | 17/17 | 16.52 s | build/viewport/review-complete-qualified.log |
| Independent DOCX/hostile corpus | 7/7 | 87.07 s | build/docx-io/review-complete-qualified.log |
| Writer contracts/example | 2/2 | 0.70 s | fltk-writer/build/ui-split/review-complete-qualified.log |
| Standalone core contracts | 1/1 | 0.10 s | turjan-docengine/build/full/review-complete-qualified.log |

New committed synthetic fixtures exercise scoped/relocated OPC parts, hierarchy
counters and explicit style-list cancellation, first/default headers, static date
metadata, field recomputation/deletion, page-frame hit precedence, structured math
replacement/deletion/Undo, exact recovery and repeated DOCX geometry. Hostile frame,
property, field and math inputs fail explicitly. Native owned-window tests cover
frame pointer hits at 80/100/125 percent, local Ctrl+A, replacement, shared-view
publication and Undo. Actual Application Open/format/Save/Open is also exercised.
The final native test correction restored mouse dispatch accidentally swallowed by
an inline test comment; no production hit-test change was needed for that finding.
These are process-local FLTK event tests, not a full OS input/DPI stress campaign.

The equation has semantic OMML export, an atomic source slot, SDK replacement and
shared shaped screen/PDF layout. A dedicated formula-editing dialog, full OpenType
MATH assembly, arbitrary mathematical structures, generic wrapping/rotated/filled
frames, body page-field fixed-point flow, multiple sections/even headers, general
review metadata and non-Windows/clean-machine qualification remain open. No new
external dependency or office-process requirement is introduced. See ADR 110 and
the one shared ROADMAP for ownership and bounded acceptance.


Dependency delivery for the bounded memo gate: engine **c9e79a7 (0.34.0)**
and writer **fae2754 (0.16.0)**. Private input and generated comparison artifacts
remain outside version control.


## Complete long-book file/edit gate (2026-12-11)

Turjan++ 0.35 and writer 0.17 admit the complete private book through normal strict
DOCX import, without loss approval or a reduced derivative. Original DOCX/PDF files
remain read-only and untracked. Source SHA256 is
2665d9caa985f050470fded8e3b9ec2a0a3b87f328c83636aa6a6844c346011d;
Word PDF SHA256 is 563afc3bec6f9b3a7d6a1485a8e1053aeb4807467e3ce6a08a8c4f634f9f39d9.
No private filename, prose, URL, image, rendered page or recovery artifact is committed.

The full source contains 4,777 body paragraphs, 475,078 Unicode characters/control
tokens, 22 footer parts/26 footer paragraphs, nine sections, two tables and four
PNG occurrences. Effective section/footer bindings, inactive first/even variants,
explicit empty footers, mirrored margins and page restarts remain canonical data.
Hard inline page breaks retain source positions. A paragraph-relative rotated
picture and a legacy wide-wrapped rectangular text frame retain their content,
appearance and anchors. Legacy VML normalizes to editable DrawingML on export.
No second text/layout model or per-file admission exception was introduced.

Original and edited workflows each pass the initial save and two further strict
save/reopen generations. All six produce **309 pages, 4,803 canonical paragraphs,
two tables and zero layout issues**. Retained geometry is exactly equal within
each route: full SHA256 d3772122bf3fad938a1d5673eb08c1ccc0af2e4d8a504c5ad553fdc13f8436d6;
edited SHA256 0340789dd86565e32af3b0fde77dbbc54ba7296ff474fca8808aac0d481fa6e0.
The original import reports seven informational normalizations; subsequent saved
imports report no notices. Independent ZIP/XML/Pillow comparisons preserve source
paragraph strings, tabs, line/page breaks, soft hyphens, field caches, resolved
section/footer semantics and every decoded RGBA image exactly across the three
full saves. Edited saves two/three preserve the first edited save's content.
The source hash is unchanged. This establishes content preservation, not original
OPC bytes, media compression or unrelated Word metadata.

The edit route changes first paragraphs across owned body/secondary stories, a
table cell, character formatting and image dimensions, with Undo/Redo and exact
checkpoint v33 roundtrip. Existing versions 1..32 retain their byte representation
when the added book features are absent. An explicit-path native test on the full
private input passes eight rapid text events while layout is pending, grouped Undo,
whole-document Ctrl+A/replacement/Undo, local footer/frame editing, shared revision
publication in two owned windows and strict in-memory save/reopen. Actual host
Open/format/Save/Open has separate synthetic footer coverage. Tests use process-
local FLTK events, never the system clipboard or desktop input/preferences; these
are not a complete physical input/DPI stress campaign.

All 309 Word/native page pairs were rendered using Poppler and visually inspected
on seven contact sheets; enlarged checks cover the colophon, picture, frame and
typography. The final frame page was checked again after the last export rounding
correction. The complete content is readable and no layout issue is reported, but
**Word line/page boundaries do not match throughout**. Part-title/blank pages can
shift before later resynchronizing. Equal 309-page counts are not Word pagination
equivalence or publication-ready proof. These differences remain active work.

One quiet full import/recovery/layout/PDF/DOCX diagnostic took **6.79 s** with
**192,802,816 bytes peak working set (about 184 MiB)** on this Windows machine.
This is one observed pipeline, not UI-open latency, warm editing p95, a sustained
multi-view campaign or a performance guarantee. Ignored build/book-compatibility
contains final-full-1..3, final-edited-1..3, final-cycles.json,
final-source-preservation.json, native-input.log, performance.json and comparisons.
Prior evaluation/memo regressions still produce two pages/43 paragraphs and seven
pages/218 paragraphs respectively, with zero layout issues.

New independent synthetic fixtures cover three sections, generated/restarted page
numbers, empty/numbered footer parts, facing-page margins, hard breaks, a legacy
frame, rotated picture, section split/Undo, footer-local selection/replacement,
exact recovery and repeated strict DOCX saves. Malformed footer relationships fail
before publication. A trailing page-break source marker retains a visible caret
without introducing an extra empty line. Source and installed consumers are tested
separately; no timeout, font file or global user preference was changed.

Continuous/odd/even starts, mixed physical section geometry, general section-local
headers/note policies, full section-properties UI, narrow side wrapping, frame
chaining/autofit, arbitrary VML/effects, exact Word typography and non-Windows/
clean-machine distribution remain unqualified. See ADR 111 for module boundaries
and Make or Reuse Open Source decisions. No external dependency was added.

Windows/MSVC Release: **139/139 CTest entries passed**. Builds and native fixtures
run serially, with compilation complete before native windows open.

| Suite | Passed | Time | Ignored evidence log |
|---|---:|---:|---|
| Source application/model/recovery | 52/52 | 69.04 s | build/Release/book-complete-qualified.log |
| Installed layout/renderer | 59/59 | 95.20 s | build/layout/book-complete-qualified.log |
| Installed native two-view/input | 17/17 | 15.38 s | build/viewport/book-complete-qualified.log |
| Independent DOCX/hostile corpus | 8/8 | 70.09 s | build/docx-io/book-complete-qualified.log |
| Writer contracts/example | 2/2 | 0.86 s | fltk-writer/build/ui-split/book-complete-qualified.log |
| Standalone core contracts | 1/1 | 0.22 s | turjan-docengine/build/full/book-complete-qualified.log |

The new footer input fixture initially dispatched off-screen coordinates at larger
zooms. It now starts from another body selection, scrolls the retained footer point
into view and checks canvas bounds and the exact source offset before/after the
synchronous pointer event. Event polling cannot interleave the old body's deferred
caret reveal with that event. This strengthens the test; no production timer,
hit-test contract or timeout was changed. The complete installed native suite then
passes. Footer fixture import also honors the live document's ID frontier instead
of feeding a modified live checkpoint into replace_document.

Dependency delivery for this bounded book gate: engine **f49ca1d (0.35.0)** and
writer **429f632 (0.17.0)**, committed/pushed before the Typelior consumer delivery.
The preview comes from the qualified source application's table-spans target;
its ignored BUILD.txt records all repository hashes and the executable SHA256.

## Structured-report whole-file/edit gate (2026-12-11)

SDK **0.36.0** / writer **0.18.0** admit the next private eleven-page report
without permissive import. The original DOCX SHA256 is
`e5c66f0b325089ddf7b15609a4510469da32b36cdeddecd77a8cff6dbc3877b9`;
its supplied Word PDF SHA256 is
`b331a3b272cf7f9de61da27ab7e604965dcd93989212089d9921a7cb24709a32`.
Both originals remain unchanged, read-only and untracked. No private filename,
prose, picture or PDF is committed; generated acceptance artifacts remain ignored.

The complete model has **211 body/cell paragraphs, 225 canonical paragraphs, six
tables, seven sections, four independent header parts, ten page-relative text
frames, two image occurrences and twelve local controls** (eleven scalar and one
whole-cell). Alternate VML fallback branches are not duplicate authored content.
Strict import reports sixteen information normalizations and no unsupported issue.
Source/edited renders each have **eleven pages and zero layout issues**. Intentional
blank pages two and six, independent section headers and final page-count fields
remain present. This is actual native engine output, not the supplied Word PDF.

The original and deliberately edited routes each pass **three strict save/reopen
generations**, including exact checkpoint recovery. An independent ZIP/XML/Pillow
inventory compares visible paragraph/field/control caches, independent header
contents, decoded image occurrence pixels, control types/alias/tag/choices,
effective section-header bindings and page formats. All source inventories match
on the full route; subsequent edited saves match the first edited result. The edit
route changes body/header/frame/cell text with formatting and picture dimensions,
then exercises Undo/Redo. Synthetic model and actual modal host tests additionally
exercise typed local-control changes, invalid choices/dates, cancellation and Undo.

All line-geometry CSVs match within each route. Full geometry SHA256:
`7c0515634c62e724831402b6621d8dfff6aa1b1d18e7dca9a4903f6b8654f808`;
edited geometry SHA256:
`7e647a367f3ad20de21a07e438c1e027ae90de9c5f8c6a76b03a260e5249fbb1`.
The generic explicit-path native test also passes on the complete original: eight
rapid characters while layout is pending, grouped Undo, whole-document Ctrl+A,
replacement/Undo, header/frame hit/edit/Undo and two shared views, followed by a
strict save/reopen. Only test-owned windows and process-local event payloads are
used; Word, the system clipboard and normal application preferences are untouched.

This qualification found a real selection bug: pre-removing inline fields erased
their source atoms before snapshot-based selection intervals were applied, shifting
those intervals a second time. Block replacement now pre-removes only zero-width
metadata; ordinary source erasure removes inline atoms once. Fully selected index
ranges remove their owned index definitions. Synthetic and complete-document native
replacement/Undo regressions cover the fix. Native pointer probes now target the
visible interior of a glyph/clip region, assert canvas bounds and exact source
positions, and synchronously dispatch after scrolling; no production timing,
timeout or hit-test policy was weakened.

All eleven Word/native pages were visually compared, with enlarged checks on pages
four (narrow date cells), five (contents), seven (numbered headings/lists) and ten
(conditional risk-table appearance). The final PDF's eleven Poppler page rasters
match the reviewed native rasters exactly. **This is not pixel-exact Word parity**:
line/paragraph spacing, contents indentation, table extents and date wrap positions
still differ. Date text is complete and editable; it can wrap differently within
its atomic control. Equal page counts are not a general pagination guarantee.

The declared normalizations are explicit:

- External document-management bindings are **detached to local controls**. Visible
  values, type, choices and local metadata survive. No SharePoint/XPath/server
  synchronization is implemented or implied; the import report says so.
- Conditional table font/fill/margins/supported edges are materialized as direct
  appearance. Direct source overrides win. Named live table-style editing and
  arbitrary manual condition-mask authority remain open.
- Frozen autofit, explicit theme RGB fallbacks, proofing metadata, Symbol bullets
  and unused complex-script formatting on ASCII source retain their existing
  information reports. Actual unsupported script/property behavior still rejects.

A spanning TOC keeps its standard instruction, editable result paragraphs, links
and fourteen semantic bookmark-page fields. Final displayed page references are
recomputed with a bounded eight-pass pagination loop without mutating source
caches/history. Decimal PAGEREF with hyperlink/MERGEFORMAT switches is admitted;
relative/custom result switches reject. **Generating a fresh heading list after
heading additions/removals is still pending.** It is distinct from projecting
current page numbers. Mixed paper sizes/horizontal margins, varying-margin footnote
reservation, mixed text/field wrapping, complete section/index-options UI, exact
Word typography, non-Windows and clean-machine distribution remain unqualified.

Independent relocated OPC fixtures cover continuous section inheritance/vertical
margins, scalar and whole-cell controls, narrow date wrapping, conditional table
appearance/direct overrides, spanning TOC ranges, block-ended bookmarks, moved
PAGEREF targets, source-cache stability, recovery and three saves. Missing targets,
relative reference switches, unclosed indexes and genuinely missing grid cells
fail explicitly. No source-specific conversion branch or external dependency was
added. See writer ADR 112 and the adjacent module/API designs.

Windows/MSVC Release: **143/143 CTest entries passed** after the final converter
rebuild. Compilation completed before native fixtures; all suites ran serially.

| Suite | Passed | Time | Ignored evidence log |
|---|---:|---:|---|
| Source application/model/recovery | 55/55 | 99.29 s | build/Release/plan-final-qualified.log |
| Installed layout/renderer | 59/59 | 73.15 s | build/layout/plan-final-qualified.log |
| Independent installed DOCX/hostile corpus | 9/9 | 55.28 s | build/docx-io/plan-final-qualified.log |
| Installed native two-view/input | 17/17 | 18.33 s | build/viewport/plan-final-qualified.log |
| Writer contracts/example | 2/2 | 0.77 s | fltk-writer/build/ui-split/plan-final-qualified.log |
| Standalone core contracts | 1/1 | 0.15 s | turjan-docengine/build/full/plan-final-qualified.log |

Earlier real-file regressions remain two pages/43 paragraphs (evaluation), seven
pages/218 paragraphs/eleven tables (memo) and 309 pages/4,803 canonical paragraphs/
two tables (book), each with zero layout issues. Ignored build/plan-compatibility
contains final-full-1..3, final-edited-1..3, final-cycles.json, native-input.log,
final-visual.json, comparison rasters and regression outputs. No new performance
percentile or platform claim is made by this delivery.

Dependency delivery: engine **c482cd3 (0.36.0)** and writer **8f4701b (0.18.0)**
are committed and pushed before this host increment. The preview copies the tested
source application's table-spans executable; its ignored BUILD.txt records the
exact repository revisions and executable SHA256. The executable is not started
against the user's normal preferences or recovery store by this qualification.

## Equal-width short-document file/edit gate (2026-12-11)

SDK **0.37.0** / writer **0.19.0** admit the supplied short two-column document
without permissive import. The unchanged original DOCX SHA256 is
`59fa4a507e16fd57bce298b8ce467bf87d3a19e7fd817801462aee578c2aaeb9`.
The original remains read-only/untracked. No private filename, prose or source
artifact is committed; synthetic OPC/model/native regressions use independent data.

The full source has **42 paragraphs, five soft breaks, two equal-width text columns
and a separator**, with no tables or anchored objects. Its authored gap is 709
twips; column width is 4,878.5 twips within the original paper/body margins. The
native result has **one page, zero layout issues and one information notice** for
language/proofing metadata. The DOCX's cached application page count also says one;
this cache is not a Word rendering reference. No supplied Word PDF accompanies
this input, so **Word raster and exact balancing equivalence are unqualified**.

PageSetup owns column count/gap/separator independently from table grids. Existing
Edit::set_page, snapshots and Undo remain authoritative. The ordinary paginator
shapes at column width, advances columns before physical pages and keeps explicit
page breaks physical. Only the last physical page receives bounded balancing, at
most sixteen capacity trials. Trials preserve keep-lines, keep-with-next boundaries
and widow constraints that were feasible in the full-height baseline. Source text,
IDs and original physical dimensions never become a synthetic narrowed document.
Single-column documents retain one pass and skip horizontal column translation.

Retained lines identify their physical text column. Pointer hits consider its
horizontal extent; native Up/Down follows body reading order and translates preferred
x between column origins. Selection paint covers both columns, while canonical
selection/history remain one body story. The generic native test explicitly clicks
the right column (including paragraphs spanning columns), types at the exact source
offset, verifies the shared second view and Undo, then checks Down/Up crossing the
column boundary. It also exercises burst typing, whole-document Ctrl+A, replacement/
Undo and strict save/reopen. All windows/events are test-owned; the OS clipboard,
normal application preferences/recovery store and Word are untouched.

Original and edited routes each pass **three strict DOCX save/reopen generations**,
with exact conditional v35 recovery. Independent ZIP/XML inspection compares every
visible paragraph/soft-break character, resolved font family/size/bold/italic,
column properties, paper and body margins. All inventories match the original on
the full route and the first edited result on later edited saves. The edit route
changes text and character formatting, then checks Undo/Redo. Font resolution and
rendering use the actual document fonts rather than a replacement-font derivative.

Retained line geometry is identical across all generations within each route.
Full geometry SHA256:
`3f29b74a827ec009785e1a987b885990a6a87c4ee2aff0927bd5ae5d70ab70c6`;
edited geometry SHA256:
`50d8dd597eab621ed29d35afce2a3ec8ecff21a30a5d14646048192f6eecea52`.
Both final original/edited PDF pages were visually inspected. Their first- and
third-generation Poppler rasters match exactly. This establishes native roundtrip
stability, not Word layout parity. The final complete import/recovery/layout/PDF/
DOCX routes took 0.206..0.261 seconds per observed process on this Windows machine;
these few diagnostic observations are not UI editing p95 or a performance guarantee.

Independent synthetic tests cover count/gap/separator, three columns, balanced
heights, selection rectangles, second-column source hits, physical page-before/hard
breaks, overflow to later physical pages, page-setting history, exact recovery and
three saves. Invalid counts/gaps and unequal widths reject. An inactive one-column
gap difference does not change flow or trigger mixed-column rejection. Zero-height
page-break markers do not invent another page before a page-before paragraph.

The final balancing refinement adds explicit kept-paragraph and three-line widow
cases. Artificially shortening a balancing trial must not relax a constraint that
fits at full physical height. The widow fixture explicitly enables the policy;
core native ParagraphLayout defaults to disabled, distinct from DOCX-resolved
policies. This corrected a test assumption without changing the engine default.
The final refinement was rebuilt for source and installed consumers; targeted
fixture/model/native tests pass **3/3 in 1.71 s**, followed by the complete private
native workflow, six fresh save routes and all four real-file regressions.

The broader Windows/MSVC Release campaign passes **147/147 CTest entries**. It ran
serially after compilation. The subsequent balancing refinement only changes the
multi-column path; its affected tests/private routes were repeated as described.

| Suite | Passed | Time | Ignored evidence log |
|---|---:|---:|---|
| Source application/model/recovery | 58/58 | 81.48 s | build/Release/columns-final-qualified.log |
| Installed layout/renderer | 59/59 | 67.67 s | build/layout/columns-final-qualified.log |
| Installed independent DOCX/hostile corpus | 10/10 | 61.20 s | build/docx-io/columns-final-qualified.log |
| Installed native two-view/input | 17/17 | 16.31 s | build/viewport/columns-final-qualified.log |
| Writer contracts/example | 2/2 | 0.99 s | fltk-writer/build/ui-split/columns-final-qualified.log |
| Standalone core contracts | 1/1 | 0.16 s | turjan-docengine/build/full/columns-final-qualified.log |

Prior actual-document renders remain two pages/43 paragraphs (evaluation), seven
pages/218 paragraphs/eleven tables (memo), 309 pages/4,803 canonical paragraphs/two
tables (book), and eleven pages/225 paragraphs/six tables (structured report), all
with zero layout issues. The ignored build/short-document-compatibility directory
contains qualified-full-1..3, qualified-edited-1..3, qualified-cycles.json,
qualified-native-input.log, keep-qualified.log, qualified-visual.json and regression
outputs. Earlier pre-refinement artifacts remain separately identifiable.

The first column layout profile supports one fixed equal-width paragraph-body
configuration. Unequal widths, manual column breaks, intervening section changes,
and columns interacting with tables, secondary stories, fields or anchored objects
remain explicit later profiles. No column-configuration UI, broad Word fidelity,
incremental-performance percentile, non-Windows or clean-machine qualification is
claimed. No external dependency or separate text/shaping engine was introduced.
See writer ADR 113 and adjacent source/API/module designs.

Dependency delivery: engine **5f21d43 (0.37.0)** and writer **7553de5 (0.19.0)**
are committed/pushed before the host increment. The preview copies the qualified source application's table-spans
executable; its ignored BUILD.txt records dependency revisions and executable
SHA256. Normal application preferences/recovery are not used to auto-launch it.

## Actual Word column-reference correction (2026-12-11)

SDK **0.37.1** / writer **0.19.1** correct an assumption in the first column slice.
The newly supplied Word PDF SHA256 is
`e7cce56be283580b6a90d88c17b3886c752ba02c2b891d6e4cb19e61a524ba9f`.
The original DOCX remains
`59fa4a507e16fd57bce298b8ce467bf87d3a19e7fd817801462aee578c2aaeb9`.
Both inputs are unchanged/read-only/untracked. Their private text/PDF/raster data
and per-line numeric inventories stay in ignored build output.

The first release automatically balanced every final multicolumn page. That moved
part of the first text into the second column, unlike Word's ordinary full-height
left-to-right fill in this input. The prior 147-test/three-save gate established
source preservation and self-consistent native geometry, **not Word layout**.
The actual reference disproves that balancing assumption; its preservation
measurements remain historical rather than evidence of Word equivalence.

Ordinary document ends now fill columns at their full available height. Bounded
balancing requires the explicit continuous-tail profile. The reader retains that
tail's standard section metadata even without header/footer relationships, so a
strict save/reopen cannot silently switch balancing intent. Independent normal and
continuous fixtures now have different expected heights; both strict routes retain
their standard metadata/geometry. Keep/widow tests explicitly activate the balanced
profile. Intervening section and compatibility-switch interactions remain outside
the bounded column profile. No authored font, indent, paper size, margin or text
was altered to fit the reference.

The separator now follows occupied flow height and uses a three-quarter-point
stroke. Its native bottom is 415.3945 pt versus the reference 415.49 pt; both begin
at 36 pt. Horizontal center is 297.65 pt in both. Word's emitted rectangle is
0.72 pt wide; the native rule is 0.75 pt. This is measured small raster/quantization
variation, not a claim of identical PDF drawing commands.

Poppler extraction compares **all 32 visible lines** against the actual Word PDF:
identical line texts and breaks, **zero physical-column mismatches**. Measured
maximum differences are **0.060112 pt at line starts**, **1.551017 pt vertically**
and **1.229239 pt at right edges**. The glyph bounding-box heights match. These
remaining font-baseline/leading and advance differences are explicitly unresolved;
there is no pixel-exact Word-equivalence claim or private document-specific offset.
The same reference guard rejects the previous automatically balanced result.
All text/page images were visually compared side by side after final rendering.

The full 42-paragraph, one-page source still has zero layout issues and one
language/proofing information notice. Original and edited routes each pass three
strict generations, exact recovery and independent visible text/font/size/emphasis/
column/page inventory checks. Geometry is identical within each corrected route:
full SHA256 `ff1ee3bfa0fc3814d080e68c673f20e4011f9fca8c2a193f56c3ff8e3850cd40`;
edited SHA256 `beea9129e0a99cded2eafa86b7b991dd564372e139c0a16b97a75da55a2295a5`.
First/third original PDF rasters also match exactly. The complete private native
probe passes exact right-column hit/edit/shared-view/Undo, column-boundary Up/Down,
burst typing and whole-document selection/replacement/Undo, followed by strict save.
Only owned windows/process-local event payloads are used; Word and user preferences,
normal recovery state and system clipboard are untouched.

Windows/MSVC Release: **147/147 entries pass after the correction**. Builds and
suites run serially; compilation finishes before native fixtures open.

| Suite | Passed | Time | Ignored evidence log |
|---|---:|---:|---|
| Source application/model/recovery | 58/58 | 77.02 s | build/Release/column-reference-qualified.log |
| Installed layout/renderer | 59/59 | 98.35 s | build/layout/column-reference-qualified.log |
| Installed independent DOCX/hostile corpus | 10/10 | 71.69 s | build/docx-io/column-reference-qualified.log |
| Installed native two-view/input | 17/17 | 16.36 s | build/viewport/column-reference-qualified.log |
| Writer contracts/example | 2/2 | 0.74 s | fltk-writer/build/ui-split/column-reference-qualified.log |
| Standalone core contracts | 1/1 | 0.10 s | turjan-docengine/build/full/column-reference-qualified.log |

Actual prior-file regressions remain two pages/43 paragraphs (evaluation), seven
pages/218 paragraphs/eleven tables (memo), 309 pages/4,803 canonical paragraphs/two
tables (book), and eleven pages/225 paragraphs/six tables (structured report), all
with zero layout issues. No dependency, data-format version or public API was added.
The existing v35 recovery retains the explicit final section. See ADR 113 and
adjacent converter/layout/test designs for the corrected ownership and limits.

Ignored build/short-document-word-reference contains qualified-reference.json,
qualified-comparison.png, qualified-visual.json, qualified-cycles.json,
native-input.log, before-reference-rejection.log and source/edited save/regression
artifacts. Numeric tolerances characterize this input; they do not establish
arbitrary-font/document or non-Windows parity. The next acceptance is shared font
baseline/advance behavior, not another roundtrip-only assertion.

Dependency delivery: engine **b5f4a46 (0.37.1)** and writer **c8a4811 (0.19.1)**
are committed/pushed before the host correction. The fresh preview copies the
qualified source table-spans executable; its ignored BUILD.txt records exact
repository revisions, executable SHA256 and unresolved font-placement limits.
