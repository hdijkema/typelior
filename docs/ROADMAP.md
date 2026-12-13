# Shared roadmap: Turjan++, fltk-writer and Typelior

Updated 2026-12-13. **This is the single planning document.** It contains the
shared development phases, detailed table/formatting/floating/DOCX plans and the
phase-delivery journals. The superseded plan files have been removed.
Test evidence remains in [QUALITY.md](QUALITY.md); API contracts and architecture
records stay beside their owning modules.

Read the current execution order first. Detailed feature checkboxes retain their
established IDs and supported scope. Dated delivery records later in this file
are historical: an old "next" or "not implemented" statement describes its date,
not today's priority or capability. Do not treat every historical unchecked item
as a second current backlog.

## Reusable editor ownership correction (2026-12-13)

The source-backed [ownership audit](ARCHITECTURE.md#ownership-audit-2026-12-13)
confirms that reusable dialogs/controllers have accumulated in Typelior. The
canvas/engine split is correct; the complete editor UI must become reusable too.
Prioritize this correction before adding more Application-bound editor UI.

- [x] Inventory production/test ownership, direct Application coupling and actual source size.
- [x] Extract public headless paragraph formatting policy/commands into fltk-writer::formatting (0.24.1); Typelior and a second installed consumer use the same implementation.
- [x] Set complete editor/ribbon, environment IO/HTTP, print and optional office object-model ownership in writer ADR-121.
- [ ] Extract the document-specific ribbon into writer using generic fltk-ribbon primitives; keep bare-canvas use optional.
- [ ] Introduce concrete replaceable file/transport operations during workflow extraction; keep credentials and local/HTTP/database policy in environment adapters.
- [ ] Implement reusable print/preview workflow over canonical engine rendering and an optional replaceable printer adapter.
- [ ] Extract selection-aware editor actions/state and remove Application dependencies from reusable property dialogs; retain existing engine commands/history/read-only guards.
- [ ] Put font/paragraph/style/table dialogs, styles panel/preview and default context/formatting UI in an optional fltk-writer UI target using existing generic libraries. Keep the canvas independently embeddable; hosts retain presentation and replacement hooks.
- [ ] Reduce Typelior to application composition, window/file/preferences/recovery policy; separate its smoke sources into explicit test builds.
- [ ] Qualify the extracted APIs from a small second host/embedding consumer and the existing Typelior integration suite, including native selection, Undo/Cancel, read-only, theme/translation and custom context replacement.

The headless formatting slice is delivered; dialogs, ribbon, environment hooks
and printing remain planned extraction. The 3,166-line candidate group plus
parts of main.cpp is a starting inventory, not a mechanical whole-file move.
Historical recovery codecs and host-level engine/PDF campaigns keep their own
responsibilities. No second framework or document model is proposed.

First-slice validation: 15/15 selected writer/installed-consumer/model/native UI
checks pass; see [QUALITY](QUALITY.md#first-reusable-editor-extraction-2026-12-13).
Dialogs, ribbon and environment/print interfaces are not yet extracted.

## Engine repository under FLTK (2026-12-13)

The engine now lives at FLTK/turjan-docengine beside fltk-writer and Typelior.
Source defaults, cross-repository links and active installed-package paths follow
that location. The old full build is retained; a fresh engine build and explicit
consumer reconfiguration replace its obsolete absolute CMake paths. Repository
placement does not change engine independence, public API or feature qualification.
See QUALITY for the executed relocation checks.

## First adjacent PDF/DOCX qualification (2026-12-13)

- [x] Discover/test the twelve supplied adjacent pairs, preserve originals and inspect all thirteen reference pages/fonts.
- [x] Qualify strict preservation/editing for bnc773061 and xml_space, including shared native views, Undo and saved geometry.
- [x] Reuse the local runner with --paired-only; keep all ten rejected imports as failures and full Word fidelity unqualified.
- [ ] Resolve missing/default frame properties and named placement, signed table indents and legacy percentage sizing.
- [ ] Define a reference default profile for documents without authored font/page setup and close observed baseline/line-metric drift.
- [ ] Continue review, grouped shapes/connectors, nonrectangular shapes and legacy frame/wrap semantics using the supplied PDFs; reading/display/preservation targets remain even where native drawing authoring is not planned.

Current supplied copies give **2/12 native preservation/editing passes, 10 import
gaps**. Even the two admitted files have visible PDF differences; they are not
Word-layout passes. Local detailed report: build/libreoffice-pdf-pairs-20261213/REPORT.md.
One current source differs from its upstream pin; local-pair evidence and pinned
corpus identity must remain distinct. See QUALITY for actual checks and artifacts.

## Word-authoritative OOXML imports and DOCM/Lua direction (2026-12-13)

Local originals and Word references are grouped in
[tests/libreoffice-tests](../tests/libreoffice-tests/README.md), outside build cleanup.
The strict campaign consumes its documents directory; generated results stay in build.


- [x] Inventory all 164 direct DOCX fixtures from the pinned LibreOffice import directory, trace their actual C++ tests and retain byte/provenance guards.
- [x] Register strict import/export/two-cycle model-roundtrip targets; rejection, unsupported reports, crash and timeout remain failing/open cases.
- [x] Capture four actual owned Word read-only opens/saves/PDF exports and record exact logical main-story text hashes separately from model self-roundtrip.
- [x] Fix Word-confirmed OPC extension Default/Override resolution and xml:space text interpretation (SDK 0.42.1).
- [x] Expose cell margin inheritance directly in the Cell tab and qualify inherited/mixed side edits, unchanged cells, Cancel and Undo.
- [ ] Close the remaining import gaps, starting with the Word-confirmed numbering and legacy/text-relative table cases; add feature-specific Word semantic/layout/edit assertions.
- [ ] Extend inventory gradually into other sw/qa OOXML directories and DOCM, with explicit provenance and real Word observations.
- [ ] Preserve DOCM package/VBA bytes, bind native objects to Lua and qualify VBA-to-Lua migration; details in phase 7.1 below.

Word is the behavior authority for DOCX/DOCM: if Word can process the input,
failure here is our implementation gap, not an accepted LibreOffice limitation.
An unobserved input remains Word-unverified; parser rejection cannot establish
that it is invalid. The current separate campaign has 23/164 pipeline passes
and 141 open import gaps. Full Word semantic/layout/editing parity remains
unqualified even for pipeline passes. See [QUALITY](QUALITY.md) and
[setup/provenance](../tests/corpora/ooxmlimport/README.md).
The ordinary diagnostic contracts remain distinct from this compatibility score.
Ordinary regressions pass 82/82 (core 1, host 68, installed DOCX 13); the separate
compatibility CTest run keeps 141 failing targets. Fresh preview:
`build/preview-cell-margins-20261213/typelior.exe`. Native margin capture and
actual Word receipts are recorded in QUALITY. Engine `84fc456` and writer
ADR `14bba6c` are committed/pushed before the host.


## Word table corner gestures and floating placement (2026-12-13)

- [x] Separate corner selection click/toolbar request from deliberate movement; lower-corner cell drag.
- [x] Canonical body table placement, identity-preserving block move and one Undo.
- [x] Reuse real table measurement/geometry and square exclusions; margin-relative DOCX and recovery v39.
- [x] Reusable fltk-utils modeless popup and host formatting/table command composition.
- [x] Qualify matching installed source/native/DOCX/recovery regressions and deliver preview.
- [ ] Extend floating-table profiles beyond single-page fitting body tables (sections, footnotes, multiple columns, overlapping/fragmented floats).

Windows Release qualification: **173/173** broad regressions pass, followed by
additional leading-table/reanchor and independent XML/unsupported-coordinate checks.
The final actual host smoke/capture and 1,000-event ordinary typing control pass
(970 below 10 ms; maximum 24.68 ms; exact source/cold geometry).
Preview: `build/preview-table-movement-20261213/typelior.exe`.
See [QUALITY.md](QUALITY.md#word-table-gestures-and-real-floating-placement-2026-12-13).
Engine `21bf131`, writer `d22d1e7` and fltk-utils `64bb13e` are committed/pushed
before the host. The preceding control delivery below remains historical evidence.

## Word-like table selection and appearance controls (2026-12-13)

1. Make structural selection visible and predictable.
   - [x] Hovered whole-table corner and terminal resize handles.
   - [x] Cell padding, row/column gutters, drag/Shift extension and distinct selection cursors.
   - [x] Context scope, nested/RTL ownership and actual text/caret hit priority.
2. Edit the selected source range directly.
   - [x] Outer-gutter row/column plus with visible seam guide, private preflight and one Undo.
   - [x] Ribbon border style/weight/pen/scope/removal and cell fill.
   - [x] Retain detailed patterns/style inheritance, shared CSS/palettes, Dutch labels and read-only guards.
3. Qualify and deliver the reusable interaction.
   - [x] Installed native interaction, current-layout/canonical-value and strict pixel regressions.
   - [x] Per-source designs, module flow and ADR 118.
   - [x] Final matching source/installed regression and fresh preview.

Final Windows Release qualification: **148/148** CTest entries pass. The actual
host 1,000-event typing control retains 992 below 10 ms and exact current/cold
geometry. Fresh preview: `build/preview-table-controls-20261213/typelior.exe`.

Writer **bf25b11** is committed/pushed before the host. Engine **2c527df** is unchanged.

At this preceding delivery the engine/source formats were unchanged and corner
movement/mini-toolbar were still open. They are implemented by the newer increment above.
Shared-border/shading semantics already existed and now have direct host controls.
See [QUALITY.md](QUALITY.md#table-selection-and-design-controls-2026-12-13).

## Cell-split structural latency increment (2026-12-13)

1. Identify the large-document workflow cost.
   - [x] Separate candidate admission/edit, preflight, commit and current publication.
   - [x] Measure first/middle/last tables against the frozen large input.
2. Reuse existing engine measurements safely.
   - [x] Run full candidate pagination against privately copied immutable measurements.
   - [x] Rebind detached paragraph owners only after exact text/style/span comparison.
   - [x] Preserve current font generation, cold fallback, failure atomicity and Undo.
3. Qualify the integrated command.
   - [x] Actual host modal OK through current geometry/painting at three positions.
   - [x] Independent uncached geometry for candidate/commit and complete source Undo.
   - [x] Synthetic changed-input/font/failure controls and architecture documentation.
   - [x] Correct fractional-DPI LCD repair and formatting-mark Undo without weakening pixel equality.

Headless accepted-to-current-publication falls from **6.27-6.99 s** to
**0.73-0.88 s**; preflight alone falls from **5.74-6.25 s** to **0.26-0.30 s**.
The final actual host records **634-701 ms** from the real OK callback to current paint
flush. These are three-position observations, not percentile or compositor claims.
See [QUALITY.md](QUALITY.md#cell-split-structural-latency-2026-12-13).

Windows Release qualification passes **147/147** source/installed tests. A final
1,000-event typing control retains 997 events below 10 ms and exact current/cold
geometry. Engine **2c527df** and writer **6f76df8** are pushed; the fresh preview is
`build/preview-cell-splitting-20261213/typelior.exe`.

The model is not yet optimal for structural editing: checkpoint admission still
clones/validates the full graph, the proposed command is executed twice, and both
preflight and publication still paginate the complete document. Remaining work:

- [ ] Prepare/validate a structural command once while retaining atomic revision/history rules.
- [ ] Add bounded reflow from the affected table with independently proven suffix convergence.
- [ ] Extend measured structural campaigns to split rows/columns, merge, insertion/deletion and shared views.

## Immediate visible typing delivered for the large-input profile (2026-12-13)

1. Reduce canonical edit work without weakening source/history correctness.
   - [x] Share unmodified metadata and paragraph-reference blocks with mutable isolation.
   - [x] Validate the fixed text write set; retain full validation for general commands and indexed ranges.
2. Publish safe local layout immediately.
   - [x] Reuse exact unchanged paragraph flow and shared page/line payloads.
   - [x] Resume the existing paginator at checkpoints, converge on exact page/y boundaries and retain correct fallback.
3. Qualify input latency and preservation.
   - [x] Top/middle/end input/deletion/wrapping, shared-view controls and cold-layout equality.
   - [x] Complete a 100,000-event actual-host run, retaining all timing outliers and source assertions.
   - [x] Source/installed regressions, adjacent designs, ADR 117 and QUALITY evidence.
   - [x] Copy and fingerprint the exact qualified executable as a fresh preview.

The revised acceptance targets are **p90 <10 ms, p99 <30 ms, p99.9 <50 ms and
p99.99 <150 ms**. Hans relaxed p95 to p90 on 2026-12-13. The completed run records
**8.7902 / 15.8599 / 26.6370 / 48.7829 ms** respectively, with **93.236%** below
10 ms. Diagnostic p95 is 10.9143 ms; the earlier stricter target was not achieved.
Every event published current layout, original source text/identities/frontier
were preserved, and final geometry matched complete uncached pagination.

Scope is character insertion/deletion in ordinary one-column body paragraphs on
the supplied large input, including actual line/page reflow. Physical input-queue
and compositor delay are excluded. The real host includes ribbon/style dock,
system fonts and isolated automatic recovery. A separate 1,900-character paragraph
control records p99 28.2699 ms for 384 long-paragraph events; its highest peak is
33.7146 ms. See [QUALITY.md](QUALITY.md) for all populations and limits.

Qualified preview: `build/preview-responsive-typing-20261213/typelior.exe`, an exact
copy of the 100,000-event executable. SHA-256:
`d098c642031c6bcf477f59d34695c3e3d60561a7d22b37c70188f3efe7a03c0a`. It is not auto-started.

Dependency delivery: engine **b4843af (0.41.0)** and writer **8acea68 (0.23.0)**,
pushed before the host qualification commit.

Follow-up scope, outside this qualified profile:

- [ ] Extend bounded current publication to paragraph split/join and history commands.
- [ ] Extend dependency tracking for fields, notes, lists, headers, columns and complex sections.
- [ ] Broaden long-paragraph, unique-prose and multi-window percentile campaigns.
- [ ] Continue Word line/page-break compatibility qualification independently of input latency.

## Large-document compatibility and latency delivered (2026-12-12)

1. Admit the two supplied stress documents without discarding authored content.
   - [x] Solid paragraph fill and automatic-spacing inheritance/overrides.
   - [x] Validated binary image resource, shared decoding/export/recovery.
2. Measure and reduce editing work.
   - [x] Separate import, transaction, layout, publication and native visible-input timing.
   - [x] Reuse unchanged paragraph measurements with explicit font/context invalidation.
   - [x] Verify cold/warm output equality, cancellation, Undo and two shared views.
3. Qualify and deliver.
   - [x] Independent inventories, original/edited saves and actual Word-PDF comparisons.
   - [x] Source/installed regressions, adjacent designs, ADR, QUALITY and fresh preview.

The large reference contains 26,496 XML paragraphs, 576 tables and 576 picture
placements over 768 Word pages. This is a scale qualification input, not a promise
that arbitrary document sizes or exact Word pagination are already supported.
Private originals and derivatives stay outside source control.

The measured short-reference event-to-flush range is 35-54 ms. The large input
still takes 609-778 ms in two owned views, despite reducing uncached layout from
192 s to 7.5 s, and initial cached worker layout to 0.46 s. This is Release work,
not debug overhead. Both inputs pass original/edited three-generation saves and
native selection/replacement/Undo. The large first save has a bounded 0.030-pt
horizontal percentage-grid normalization; subsequent geometry is stable. Native
pagination is 11/769 pages versus Word 10/768. See QUALITY for exact scope.

Next performance acceptance:

- [ ] Incremental page reflow with a bounded invalidation frontier and cold-reference equality.
- [ ] Reduce full graph copying/validation for ordinary typing without weakening atomic history.
- [ ] Longer end-to-end host typing qualification, including documents with less repeated prose.
- [ ] Resolve remaining Word line/page-break differences without changing authored content.

Qualified preview: `build/preview-large-documents-20261212/typelior.exe`, copied
from the tested source application; it is not launched automatically.

Dependency delivery: engine **df03733 (0.40.0)** and writer **60b8b44 (0.22.0)**,
both pushed before the host.

## Margin-frame document increment (2026-12-12)

1. Retain the supplied document's editable sidebars and document policy.
   - [x] Margin-relative origin, rectangular reflection, theme fill/outline and fixed extents.
   - [x] Preserve automatic-hyphenation setting without implying dictionary-based layout support.
2. Paginate and qualify complete document behavior.
   - [x] Stabilize page-local sidebar exclusions, including preceding source paragraphs and footnotes.
   - [x] Synthetic admission, recovery, history, native input and repeated save/PDF checks.
   - [x] Compare the actual three-page Word reference and record remaining differences.
3. Deliver the integrated increment.
   - [x] Source/installed regressions, adjacent designs, ADR, QUALITY and fresh preview.

Both sidebars, all three footnotes and the PAGE footer are editable in two shared
native views. Original/edited routes retain every paragraph, physical box and page
pixel through three strict saves. All 155 source/installed CTest entries pass.
Earlier real-file acceptance inputs remain passing regressions. See QUALITY and
writer ADR 115 for the bounded profile and independently measured evidence.

Remaining reference work:

- [ ] Dictionary-based automatic hyphenation and Word line/page-break equivalence.

The Word reference has three pages; native rendering uses four, with the final
word on page four. Retaining the source hyphenation setting does not implement its
dictionary breaks. Do not change authored fonts, margins or source to force three
pages. This increment does not close the general floating-object/typography plan.

Dependency delivery: engine **5d644b8 (0.39.0)** and writer **44e56a0 (0.21.0)**,
both pushed before the host. Qualified preview:
`build/preview-sidebars-20261212/typelior.exe`, copied byte-for-byte from the tested
source application; it is not launched automatically.

## Scientific-document package delivered (2026-12-12)

1. Retain the supplied document's authored semantics.
   - [x] Fractions, scripts, indexed roots, arrays and display OMML.
   - [x] Inert external picture reference and paragraph square text wrapping.
   - [x] Hyphenation-suppression policy and inactive section protection.
2. Qualify complete read/edit/write behavior.
   - [x] Synthetic positive/negative OPC, recovery, geometry and native input tests.
   - [x] Original and edited repeated saves; independent inventory and Word-PDF comparison.
   - [x] Correct character-style toggles, paragraph gap collapse and display centering.
   - [ ] Refine Word mathematical argument sizing/operator spacing and remaining line/page-break differences.
3. Deliver the integrated increment.
   - [x] Source/installed regressions, module designs, ADR, QUALITY and preview.

The linked image has no embedded resource. Preserve its URI without network access
and show its physical placeholder; do not infer missing pixels from the Word PDF.
Formula source remains structured; a full interactive visual equation editor and
unbounded OpenType mathematical assemblies remain separate capabilities.

Dependency delivery: engine **36d0319 (0.38.0)** and writer **68d02e0 (0.20.0)**, both pushed before the host. Qualified preview: `build/preview-scientific-20261212/typelior.exe`; it is copied byte-for-byte from the tested source application and is not launched automatically.


## Word column-reference correction delivered (2026-12-11)

The newly supplied Word PDF exposes a wrong assumption in the first column slice:
normal end-of-document columns must fill left before right, rather than always
balancing. The earlier preservation/roundtrip gate did not prove Word layout.

1. Correct flow semantics.
   - [x] Distinguish ordinary document end and explicit continuous-tail balancing.
   - [x] Preserve tail metadata and match the reference separator extent/weight.
2. Qualify against the actual reference.
   - [x] Compare every visible line's column, break, x/y position and remaining deltas.
   - [x] Repeat original/edited saves, native input and source/installed regressions.
3. Deliver the correction.
   - [x] Update designs, QUALITY, dependency pins and a fresh preview.

The final Word/native comparison matches all 32 visible line texts, line breaks
and physical columns. Maximum line-start x difference is 0.061 pt. Residual font
placement remains up to 1.552 pt vertically and 1.230 pt at line ends; this is not
pixel-exact Word equivalence. The previous incorrect balanced PDF fails the same
reference guard. All 147 source/installed entries, private native edits and repeated
saves pass; see QUALITY for the measured limits.

Next typography acceptance:

- [ ] Resolve shared font baseline/leading and advance differences against actual
  Word references without per-document offsets or changing authored fonts/margins.

## Equal-column document package delivered (2026-12-11)

1. Retain the supplied short document's authored two-column structure.
   - [x] Equal-width count/gap/separator in model, DOCX and versioned recovery.
   - [x] Column flow and bounded final-page balancing through the ordinary paginator.
2. Qualify actual editing.
   - [x] Column-aware pointer/keyboard source positions, shared views and history.
   - [x] Complete original/edited strict save cycles and independent source inventory.
3. Deliver the integrated increment.
   - [x] Source/installed regressions, adjacent designs, ADR, QUALITY and preview.

At the first delivery no Word PDF accompanied this input. Its native inspection
and exact retained roundtrips established preservation, not Word layout. The active
reference correction above supersedes its unconditional balancing assumption. Unequal widths and rich multi-section column interaction
remain separate extensions, not silently flattened input.

Delivered scope: the entire 42-paragraph input is readable/editable on one native
page with two columns and a separator. Original and edited routes pass three
strict generations with exact visible text/font/size/emphasis, page/column metadata,
retained geometry and first/third-generation PDF raster identity. The 147-entry
campaign passes; final keep/widow refinement also passes targeted model/native
proofs and the private workflow. Earlier evaluation, memo, book and structured
report remain passing real-file regressions. See QUALITY and writer ADR 113.

## Structured-report compatibility package (2026-12-11)

The private DOCX/Word PDF target has eleven reference pages. Originals remain
read-only and untracked; committed regressions must use independent synthetic data.

1. Retain complete source content and structure.
   - [x] Section-local header inheritance, continuous boundaries and vertical margins.
   - [x] Typed local text/date/dropdown controls, including control-wrapped table cells.
   - [x] Multi-paragraph contents field and bookmark page-reference source semantics.
2. Qualify integrated behavior.
   - [x] Strict whole-file import, edits, Undo/recovery and repeated save/reopen.
   - [x] All-page reference comparison, source/pixel inventory and native shared-view tests.
3. Deliver one modular increment.
   - [x] Rebuilt source/installed consumers, source/API designs, ADR, QUALITY and preview.

External document-management data bindings are not network capabilities. A local
control normalization must explicitly report detachment and preserve its visible
value, type, choices and local metadata; it must never imply active server sync.
Exact Word index regeneration/layout remains separate from reading/editing all
authored content and preserving standard field structure.

Delivered scope: 225 canonical paragraphs, six tables, seven sections, four header
parts, ten text frames, two image occurrences and twelve local controls. Original
and edited routes each retain exact geometry over three strict save generations.
All eleven pages were compared with the supplied Word PDF; typography and narrow
date-cell wrapping still differ. The 143-entry source/installed campaign and the
private native two-view proof pass. See QUALITY and writer ADR 112.

## Long-book file/edit package delivered (2026-12-11)

The new private book/reference PDF contains 309 pages. Originals stay read-only;
committed regressions use independent synthetic data. Full admission, canonical
editing and repeated strict save/reopen are required, not a permissive text import.

1. Preserve book structure.
   - [x] Section boundaries, independent footer variants, page fields and hard inline page breaks across model/edit/history/recovery/DOCX.
2. Render authored objects.
   - [x] Neutral inline image shape properties, paragraph-relative rotated picture and legacy wrapped text frame, without duplicated or dropped content.
3. Qualify the integrated book workflow.
   - [x] Full source inventory, original/edited two-cycle saves, native editing and representative/all-page PDF comparison.
   - [x] Long-document runtime/memory observations, focused regressions, API/source designs and a fresh preview; keep unqualified general Word fidelity explicit.

The complete source is admitted without loss approval: 4,777 body paragraphs,
22 footer parts, nine sections, two tables and four images. The 309-page original
and edited routes pass exact retained-geometry save/reopen cycles. Native explicit-
path tests pass burst typing, whole-document selection/replacement/Undo and local
footer/frame editing in two shared views. All-page comparison is completed, with
remaining line/page-boundary differences recorded in QUALITY. Equal page counts
are not a claim of Word layout equivalence.

## Document compatibility package delivered (2026-12-11)

The current private DOCX/PDF reference received a coordinated model/layout package.
Original fixtures remain read-only and untracked; automated regressions use
synthetic equivalents. An import-only or body-only derivative is not acceptance.

1. Preserve and edit the full source structure.
   - [x] Hierarchical style-bound numbering, marker appearance, custom table defaults and discretionary hyphens.
   - [x] Distinct first/default headers, editable page-relative nonwrapping text frames, scoped images, typed fields/date controls and custom properties.
   - [x] Structured inline mathematics with faithful DOCX export and source-slot editing.
2. Qualify rendering and editing.
   - [x] Compare every reference PDF page, pagination, table flow, sidebar geometry and generated page fields.
   - [x] Exercise frame/body/table edits, atomic source objects, Undo/Redo, recovery and two save/reopen cycles without loss.
3. Deliver the integrated component.
   - [x] Source and installed consumers, targeted native regressions, updated API/source designs and a fresh Typelior preview.

The delivered scope is the seven-page horizontal memo profile. Source content,
images and structure survive strict editing/recovery/save/reopen. All reference
pages were visually checked. Minor Word typography differences and a full formula
editor remain open; the equation is structured OMML and an atomic editable source
object. Detailed qualification and limits are in QUALITY.

## Contents

- [Current status](#shared-progress-at-a-glance)
- [Execution order - start here](#shared-current-execution-order)
- [Planning ownership and reference IDs](#shared-planning-authority-and-ownership)
- [Shared phases 1-8](#shared-1-reusable-component-foundation--implemented)
- [Table capabilities and completion gates](#tables-table-editing-plan)
- [Font, paragraph and style formatting](#formatting-formatting-dialogs-delivery-plan)
- [Floating images, text frames and tables](#floating-floating-units-shared-foundation-and-delivery-plan)
- [DOCX work packages D0-D14](#docx-docx-support-plan)
- [Active DOCX correctness gates (D2)](#docx-d2-real-document-usability-in-progress)
- [Development history and phase evidence](#history)


<a id="shared-implementation-roadmap--three-levels"></a>


Structure: **phase -> work package -> concrete action/acceptance**. Current
direction is [ADR-019](../../fltk-writer/docs/adr/019-native-cpp-component.md): an independent C++
component, UTF-8 throughout, native FLTK views, Lua-first bindings (optional Scheme) and optional AI co-writing.
Make or Reuse Open Source applies to every selected facility. Word is a reference
for declared behavior; building, using and mandatory tests remain independent of it.

Product focus is writing, document structure, typography, review and publishing.
Native shape drawing, SmartArt, flowchart/diagram design, chart authoring and 3D/
presentation tools are outside the core plan, not deferred required milestones.
Keep externally produced illustrations and layout text boxes in scope. Future
import preservation/loss reporting remains an explicit compatibility obligation.
See the [scope refinement](INTERFACE-CAPABILITIES.md#product-focus).

Phases 1 and 2 are complete within their stated foundation/research scope. Phase 3
is complete for the initial basic body profile and native viewport. Work in phases
4 and 6 overlaps: usable editing, DOCX and rich-table slices are already delivered;
their broader qualification gates remain open. [Evidence and limits](#stage2-phase-2-results-and-phase-3-entry-gate).
Small early probes of tables/floats/notes/review prevent the simple prototype from
hardcoding assumptions that make the full processor impossible. They are not an
attempt to finish all those features before basic editing works.


<a id="shared-book-typography-initial-package-delivered-2026-12-02"></a>

## Book typography: initial package delivered (2026-12-02)

- [x] Expanded/condensed character spacing in points, with canonical inheritance,
  mixed/typing state, undo and compatible recovery.
- [x] Shared shaping/cluster advances, carets, line wrapping and screen/PDF
  geometry, with focused synthetic book-layout and existing table regressions.
- [x] Separate horizontal text scale and custom raise/lower properties; authored
  kerning/point threshold rather than assuming default shaping is the full feature.
- [ ] Font-aware OpenType ligature/figure/stylistic options after the core properties.

Tracking is required for practical book composition. These are engine capabilities,
not an empty Advanced settings tab. See [style scope](STYLE-CAPABILITIES.md).


<a id="shared-progress-at-a-glance"></a>

## Progress at a glance

Updated **2026-12-11**. The current increment is Turjan++ **0.37.1**, writer
**0.19.1**, fontchooser **0.2.1**, colorchooser **0.1.3** and the Typelior development
preview. **DOCX read/save/reopen reliability takes priority over additional UI.
The evaluation, memo and long-book files remain regression targets. The structured
report retains section-local headers, local controls, conditional table appearance
and contents page references. The current short-document increment adds actual
equal-width text-column flow, separators and source-correct column input.**
Source and installed consumers are qualified together; the exact campaign and
preview are recorded in QUALITY. Word line/page fidelity, broader corpus behavior
and general release/performance gates remain separate requirements.

| Phase | Current scoped status | Delivered / remaining |
| --- | --- | --- |
| 1. Component foundation | Complete within foundation scope | Canonical UTF-8, atomic snapshots/history, independent packages and shared views |
| 2. Model contracts/reference tests | Complete within model/research scope | Stable ranges, styles/page inputs, bookmark/field definitions and dependency/reference probes; field layout remains open |
| 3. Layout/paginated view | Initial body profile delivered | Shared shaping/layout/render geometry and native viewport; full incremental and rich-object flow remain open |
| 4. Usable editor/interoperability | In progress | Editing, recovery, styles, Dutch UI and DOCX Open/Save As delivered; D2 correctness, OS input qualification and optional AI proof remain open |
| 5. Incremental layout/book typography | Partial typography delivered; broader work planned | Tracking/scale/baseline/kerning exist; full incremental pagination, advanced book rules and measured performance gates remain open |
| 6. Rich objects/review | Tables substantially implemented; broader work in progress | Table A/B delivered, C/D/E scoped increments and initial DOCX tables delivered; full table parity, image layout, floats, fields/secondary stories and review remain open |
| 7. Lua/Scheme/AI programmability | Planned | Native binding design v0.3; no Lua/Scheme runtime, VBA translator or AI provider is delivered |
| 8. Anathrion/release qualification | Planned | Shared engine/widget boundaries exist; embedding extensions, clinical adapters and broad release qualification remain open |

See [QUALITY](QUALITY.md) for the actual campaigns and known
failures. Windows is the qualified platform. These statuses do not imply general
Word compatibility, complete OS-input coverage or a passed performance target.


<a id="shared-planning-authority-and-ownership"></a>

## Planning authority and ownership

**This document contains the shared priorities, detailed checkboxes and
cross-feature dependencies.** Its overview owns execution order. Each detailed
chapter owns its feature checkboxes and acceptance scope; phase summaries are
derived views. Established phase and package IDs remain stable. Superseded plan
files have been removed; links now point directly to the relevant chapter. Detailed QUALITY records
and API/architecture contracts remain supporting evidence and design documents.

| Chapter / reference prefix | Authority | Phase connection |
| --- | --- | --- |
| [DOCX plan](#docx-docx-support-plan), `DOCX:D0` ... `DOCX:D14` | File workflows, import/export coverage, loss policy and per-feature interoperability gates | 4.2 initially; feature slices also implement parts of 5/6 |
| [Table plan](#tables-table-editing-plan), `TABLE:A` ... `TABLE:F` and `TABLE:1.2`, etc. | Table structure, properties, flow and native table interaction | 6.1, with 4.1 input and 4.2 DOCX checks |
| [Formatting plan](#formatting-formatting-dialogs-delivery-plan), `FMT:1.1`, etc. | Font/paragraph/style dialogs, typography and corresponding model/layout behavior | 4.1 and 5.2; DOCX:D9/D10 map the same features |
| [Floating-unit plan](#floating-floating-units-shared-foundation-and-delivery-plan), `FLOAT:1` ... `FLOAT:5` | Shared authored placement, exclusion, object interaction and floating-table integration | 6.1; DOCX:D7 supplies the file mappings |
| [QUALITY](QUALITY.md) | Test evidence, actual versions, measurements, failures and limits | All phases; not an independent work queue |
| [Phase 3 journal](#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered), [phase 4 journal](#stage4-phase-41-progress---initial-editor-and-typelior-application), dated architecture reports and milestone entries below | Historical delivery/evidence at the stated date | Read as snapshots, not competing current priorities |

Qualify references with their prefix: `TABLE:1.2` is different from main phase
1.2; `FMT:2.1` is different from `TABLE:2.1`. DOCX D-numbers are stable work-package
identifiers, not an instruction to implement all of D3 before D4. The execution
order below resolves scheduling; real feature dependencies still apply.

Turjan++ owns canonical values, commands, layout/render and DOCX conversion.
fltk-writer owns reusable native interaction over that authority. Typelior owns
file policy, UI composition, recovery and integration/reference tests. Shared
controls, CSS and icons stay in the corresponding FLTK libraries. A DOCX mapping
and a table command must not create parallel document or geometry models.


<a id="shared-current-execution-order"></a>

## Current execution order

**Current user-selected acceptance target:** the supplied short two-column document,
now with an actual Word PDF reference. SDK 0.37.1 / writer 0.19.1 retain
authored equal-width column count/gap/separator through the existing page model,
ordinary paginator, retained input/render geometry and conditional recovery v35.
The gate is full source/format retention, native column input/history/shared views,
strict original/edited save cycles and source/installed regressions.

Next extend this bounded column slice from concrete input findings, and refine
measured Word typography/page differences and contents-list regeneration. Unequal
column widths, manual column breaks, mixed section column setups and rich column
interaction with tables/notes/fields/floats remain separate. Dedicated formula
editing, general section UI and live external bindings also remain open. No Word
PDF accompanies this target; native inspection and exact retained roundtrips do
not establish Word raster or balancing equivalence.

Finish one reviewable increment at a time. Broad legacy gates such as TABLE:1.2,
TABLE:1.3 and TABLE:2.1 stay open until their remaining scope is actually qualified;
their open state does not erase the delivered increments.

| Order | Coordinated increment | Owning detail / dependency | Completion gate |
| --- | --- | --- | --- |
| 1 - delivered (0.20.2) | Correct DOCX preservation and file safety | DOCX:D2 review gates: Undo/Open file association; saved autofit grids; theme-color fallback classification | Focused regressions for file destinations/history, exact saved grids and explicit RGB versus unresolved theme colors; no unsupported loss described as preserved |
| 2 - modern basis delivered (0.20.3); border refinement open | Align percentage/physical table-width semantics with Word | DOCX:D2 + TABLE:1.2/C/F | Shared containing-text basis, explicit modern DOCX mode, eleven retained native/Word width/indent/margin/nesting cases; exact outer-border geometry and legacy emulation remain open |
| 3 - delivered (writer 0.1.16) | Stabilize the known rotated-cell navigation failure and its failing diagnostic | Main 4.1 + TABLE:1.3/2.2, evidence in QUALITY | Controlled stale-text reproduction; complete synthetic key payloads; source-invariant null-safe smoke; explicit placement clears old physical goal; repeated installed two-window/zoom regression. Full physical-input/stress gates remain open |
| 4a - delivered (0.22 / writer 0.3) | Make Ctrl+A and mixed table/paragraph selection consistent | Main 4.1 + TABLE:1.3 + DOCX:D2 usability | One canonical block scope for pointer/keyboard, formatting/copy and atomic replacement; controlled native failure and source/installed regressions |
| 4b - implemented; qualification below | Stabilize supplied DOCX save/reopen before new editing features | DOCX:D2 + D10 outline; TABLE:1.2 rotated flow | Preserve heading/body outline in model/DOCX/recovery, safe Save As after partial import, reduced native rotated-wrap/mouse tests, explicit local DOCX/PDF copies and two-cycle geometry checks |
| 4c - in progress (0.22.3) | Expand admitted real-document coverage and explain remaining losses | Remaining DOCX:D2; D6/D9/D10 dependencies | Resolved peer-height frames and non-overflowing compact auto rows delivered; clipped long/all-rotated Word rows and border differences remain, then real input blockers: sparse rows and conditional styles; contextual spacing is delivered in SDK 0.23; section/header/field/image semantics require their coordinated model/layout slices. Localized reports, missing fonts, settings and cancellable background I/O stay open |
| 5 | Add ordinary semantic text features | DOCX:D4 hyperlinks, then D5 lists, then D3 inline fields; main 4.2/6.1 | Each feature lands across model/history, layout/input, recovery and DOCX with scoped reference evidence; fields need actual inline layout before normal Open exposes them |
| 6 | Add usable images, then shared floating placement | DOCX:D7 inline slice, then FLOAT:2-4 and its FLOAT:5/DOCX:D7 mappings | Owned resources already exist; deliver image layout before paste/import UI. Reuse shared placement for images, text frames and tables; do not require floating completion before inline images |
| 7 | Extend document structure and typography | DOCX:D6/D8/D9/D10 + relevant FMT/TABLE packages; main 5/6 | Fields precede numbered headers/footers and captions. Each missing style/paragraph behavior is implemented once, then mapped to DOCX |
| 8 | Review, automation and full release scope | Main 6.2/7/8; DOCX:D11-D14 | Review semantics precede tracked-change import; Lua/Scheme/AI use existing native operations; broad preservation, scale/platform and embedding gates remain explicit |

Steps 5-8 are the default priority after the current correctness work, not new
hard dependencies between independent features. Main 4.2's optional early AI
proposal proof may be scheduled after D2 when requested; it is distinct from
mature review/streaming support. D12's unknown-part/loss policy must be considered
before promising safe general-document saving, even though its full mechanism is
later work. D13 qualification and phase 5.1 measurements grow with every relevant
increment; they are not postponed until step 8. Do not optimize from an unmeasured
performance assumption or call a limited corpus a compatibility score.


<a id="shared-completion-and-update-rule-across-plans"></a>

## Completion and update rule

For each increment, identify its one detailed work package, affected layers and
explicit supported profile before coding. Close only the relevant feature gates:
canonical model/validation and history; shared layout/render/hit behavior; usable
native commands; recovery when authored data changes; DOCX mappings when the
feature enters the file profile; appropriate synthetic, installed-consumer and
independent reference checks. A core-only delivery can be complete for its own
contract while the end-user feature stays open. Word captures are optional test
equipment; a required compatibility gate remains pending when no capture exists,
and normal builds/tests never require Word or network access.

Update the owning detail checkboxes and QUALITY together. Refresh this overview
only when the priority, dependency or phase-level status changes. Keep earlier
measurements and dated delivery snapshots intact; mark superseded "next" text as
historical rather than creating another active queue. Existing code/ADRs remain
the authority for actual architecture and API contracts. Sections 1-8 and the
milestone journal below retain their established scope and history; use this
current overview to interpret older scoped descriptions.


<a id="shared-1-reusable-component-foundation--implemented"></a>

## 1. Reusable component foundation — implemented


<a id="shared-11-canonical-c-document"></a>

### 1.1 Canonical C++ document

- UTF-8 validation, stable paragraph IDs, explicit paragraph split/join and LF soft
  breaks; atomic edits, shared immutable snapshots and bounded undo/redo.
- Acceptance achieved: failed batches publish nothing, old snapshots stay valid,
  undo creates a new revision and IDs are not reused after undo/rollback.


<a id="shared-12-views-and-async-boundary"></a>

### 1.2 Views and async boundary

- Two diagnostic FLTK views share one model with independent paragraph selections.
  Version-checked proposals reject stale AI/background writes before invocation.
- Acceptance achieved: native lifetime/shared-state contracts, headless build,
  installed core/view consumers and per-source/API documentation on Windows.
  At the phase 1 milestone there was no text caret, shaping/layout adapter,
  pagination or AI generator. Later phase 3 additions are recorded below.


<a id="shared-2-model-contracts-and-reference-tests--scoped-gates-complete"></a>

## 2. Model contracts and reference tests — scoped gates complete


<a id="shared-21-positions-styles-and-layout-inputs"></a>

### 2.1 Positions, styles and layout inputs

Implemented: tracked ranges, affinity, insert/delete/split/join/append maps with
exact undo/redo, utf8proc grapheme boundaries, whole-paragraph resolved formatting
with group provenance, and page setup in twips. Tests exercise combining marks,
emoji ZWJ/modifiers/flags, rollback, late registrations and physical input validation.
At that model milestone, character runs, a cascading stylesheet and a text caret
were not implemented; subsequent viewport/character deliveries are recorded below.

- [x] Implement stable live ranges with insertion affinity and transforms through edits,
  split/join and undo. Keep UTF-8 byte coordinates distinct from grapheme clusters.
- [x] Introduce the initial resolved character/paragraph style model and provenance;
  define page measures and font identity independently of FLTK screen pixels.
- [x] Add revisioned bookmark/field definitions and pure REF/PAGEREF/PAGE/NUMPAGES
  evaluation. Test anchor transforms, missing targets and stale layout contexts.
- [x] Align utf8proc/HarfBuzz data on Unicode 18; qualify utf8proc 2.12.0 and expose
  the actual data version through unicode_version() (ADR-025).
- Acceptance achieved: an edit before another view's range preserves its logical text;
  combining characters/emoji stay intact; paragraph breaks and soft breaks differ.


<a id="shared-22-reference-corpus-and-reuse-decisions"></a>

### 2.2 Reference corpus and reuse decisions

Implemented/evidenced: six reproducible synthetic DOCX inputs and a Word capture
protocol in Typelior; the host-owned recovery contract in docs/RECOVERY.md; pinned
HarfBuzz 15.2.0 and FreeType 2.15.0 source inspection, independent static builds and
a passing headless font/shaping probe in Typelior (ADR-021/022). These libraries
are selected for the next adapter, not linked into ordinary production targets yet.

Completed: Cairo 1.18.6 positioned image/PDF proof (ADR-026, 2/2); table/float/
linked-frame/note/review structural research (ADR-027, 1/1); Unicode 18 alignment
with utf8proc 2.12 (ADR-025, upstream 9/9); six successful Word DOCX/PDF captures
with independent checks of seven PDF pages and an offline metadata baseline.
These are bounded research results. A cascading stylesheet and mixed character
runs remain model extensions; production topology, shaping and layout follow in
phase 3. No table editor, paginator or writer DOCX roundtrip is claimed.

- [x] Create minimal synthetic fixtures for paragraph spacing, tabs, page breaks,
  styles and Unicode; record Word version/fonts/settings where used as reference.
- [x] Capture all six fixtures with Word 16.0.20625: six DOCX copies and seven PDF
  pages. Independently verify Word self-roundtrip text, page counts/dimensions and
  inspect rendered previews. Add offline source-hash-bound metadata regression.
- [x] Select/pin shaping, font and rendering/PDF libraries through source-backed ADRs
  and independent static-build proofs: HarfBuzz, FreeType and Cairo (ADR-021/022/026).
- [x] Prototype table cells, an anchored float, linked text boxes, a separate note
  and a review-like range. Demonstrate why external topology breaks undo and record
  the canonical storage decision (ADR-027).
- [x] Define the host-owned recovery/snapshot serialization contract. The actual
  storage adapter and crash-recovery tests remain phase 4 work.
- Acceptance achieved: each fixture has an expected result and a source/rationale. Selected
  libraries build independently with documented licenses and no mandatory services.


<a id="shared-3-first-headless-layout-and-paginated-view"></a>

## 3. First headless layout and paginated view

Status: **3.1 basic body-text profile and 3.2 native viewport delivered; 4.1 in progress**. See
[the exact profile/limits](../../fltk-writer/docs/LAYOUT.md) and [current evidence](#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered).
A native read-only paginated viewport is implemented; text-caret editing and general
Word/rich-object compatibility remain later work.


<a id="shared-31-from-text-to-positioned-lines"></a>

### 3.1 From text to positioned lines

- [x] Integrate ordered story/block topology into canonical DocumentState and the
  same snapshot/undo authority (ADR-027). Table cells, linked text-box flows, notes
  and anchored image geometry share atomic history with text.
- [x] Test structural rollback, ownership, cascade deletion, anchors, immutable
  readers and compatibility with paragraph/field APIs in Typelior.
- [x] Qualify source/installed packages for the new public topology API: Typelior
  5/5 in each mode, standalone core scenarios 2/2, core/view consumers 1/1 each.
- [x] Add the optional installed fltk-writer::shaping adapter: owned immutable
  font bytes, directed glyph runs and physical twip metrics; pinned-font tests 1/1.
- [x] Add paragraph bidi/basic script itemization and explicit style/font bindings
  with whole-grapheme fallback. Reuse FriBidi 1.0.18 (Unicode 18) and libunibreak
  8.0.1 (Unicode 17 line profile), qualified through ADR-028/029.
- [x] Implement greedy line flow, grapheme emergency breaks, LTR tabs/soft breaks,
  indents/alignment/spacing, word-space justification and basic automatic/explicit
  page flow. Unsupported rich layout/RTL or justified tabs reject explicitly.
- [x] Emit renderer-neutral line/page/glyph geometry, grapheme caret/hit/selection
  queries and GDEF ligature positions with marked approximate fallback.
- [x] Verify one actual LayoutResult drives bitmap and PDF without reflow: four
  pages with 55/55/51/1 independently extracted lines, preserved text/fonts and
  two-pixel ink-envelope agreement in 55 first-page line regions.
- Acceptance achieved for [basic-flow-v1](../../fltk-writer/docs/LAYOUT.md). Installed layout suite
  passes 5/5 including upstream bidi conformance. Complex-font/script expansion,
  rich-object layout, exact line spacing and incremental/book rules remain later
  qualification/features; no Word equivalence or performance target is declared met.


<a id="shared-32-native-document-viewport"></a>

### 3.2 Native document viewport

- [x] Add optional reusable paged-view/renderer targets with separate installed
  exports; preserve independent core, layout and diagnostic-view use (ADR-030).
- [x] Share one background LayoutSession across native views/windows. Coalesce and
  cooperatively cancel obsolete jobs; reject stale results/hits and join workers.
- [x] Paint canonical glyph geometry as pages with native scrollbars, zoom/fit,
  monitor-density sampling and a bounded LRU of visible-page tiles.
- [x] Support independent tracked mouse/drag selection and page hit transforms;
  show workspace light/dark without changing authored paper or pagination.
- [x] Demonstrate text/style/page commands in Typelior with actual regular/bold
  font faces and current shared page results; retain the diagnostic mode separately.
- [x] Qualify installed viewport scenarios and actual screen/PDF output: 2/2,
  55 first-page line regions within three device pixels, embedded fonts/Unicode;
  retain the four-page canonical bitmap/PDF proof, 5/5 layout suite.
- Acceptance achieved for [the initial viewport](../../fltk-writer/docs/VIEWPORT.md). Source and
  installed Typelior suites pass 5/5 each. Zoom retains the exact LayoutResult;
  geometry maps back to intended UTF-8 carets. Only Windows is qualified.
  This is read-only page interaction plus host command buttons. Typing/IME,
  autoscroll dragging, recovery, general font discovery and long-document latency
  remain open; raster sampling currently runs on the GUI thread.


<a id="shared-4-usable-editor-and-early-interoperability"></a>

## 4. Usable editor and early interoperability


<a id="shared-41-input-editing-and-recovery---in-progress"></a>

### 4.1 Input, editing and recovery - in progress

- [x] Add headless body-text replacement, hard/soft breaks, whole-grapheme deletion,
  tracked selection and typing groups over the canonical transaction/history API.
- [x] Connect native keys, UTF-8 composition replacement, plain clipboard, caret,
  basic navigation and read-only mode. Reject stale composition after another view edits.
- [x] Share document/layout/history across actual editing windows, including a
  Typelior New window command and scoped/deferred window lifetime.
- [x] Keep published pages visible during pending layout; repaint changed glyph
  regions and overlays only, reuse unaffected tiles, and verify partial/full pixel
  equivalence. Background pagination is still complete; phase 5 remains open.
- [x] Provide a first usable Typelior shell: one central page view, reused toolbar,
  undo/redo/cut/copy/paste, selected-character font controls, paragraph alignment,
  zoom and status.
- [x] Reuse fltk-css for Office light/dark chrome and preserve authored layout.
  Copy host-translated labels/menu items at runtime; gettext can supply the callback.
- [x] Render filled, theme-dependent selections with contrasting glyphs; align all
  selected body paragraphs (left/center/right/justify) in one undoable operation.
- [x] Add logical Ctrl+Left/Right word movement and Ctrl+Shift selection using the
  pinned Unicode categories, with grapheme safety, paragraph skipping/table barriers
  and native/headless tests. No dictionary/UAX29 or visual-bidi claim is made.
- [x] Add Ctrl+Backspace/Delete with exact selection deletion, paragraph-clamped
  word spans, one-separator edge joins, atomic undo/redo/reference restoration and
  no-op table/document barriers; qualify headless/native command paths.
- [x] Add coherent checkpoint/frontier import and host-owned versioned SQLite
  recovery: background coalescing, durable publication, recent history, corruption
  fallback and stale-process protection. Normal app startup restores its local document.
- [x] Verify headless/native command paths, cross-window undo, complete graph codec,
  retention and actual application restart after an abruptly abandoned SQLite transaction.
- [ ] Qualify real Windows IME/dead-key/candidate UI, cancellation/CJK font coverage
  and external system clipboard. Current tests cover the FLTK event adapter and
  in-process clipboard only; other platforms remain unqualified.
- [ ] Refine dictionary/visual-bidi navigation, pending-layout vertical keys and drag
  autoscroll. Bundle/select actual translation catalogs and qualify the full input flow.
- Acceptance is **partly achieved** for [the initial editing profile](../../fltk-writer/docs/EDITING.md).
  Automated basic editing and recovery are implemented; the open qualification
  tasks above prevent marking 4.1 complete. [Host recovery details](RECOVERY.md).


<a id="shared-42-early-interoperability-docx-and-an-optional-ai-proof"></a>

### 4.2 Early interoperability: DOCX and an optional AI proof

The two outcomes below are independent acceptance gates. DOCX progress does not
imply an AI provider exists; leaving the optional proof open does not undo a
qualified DOCX delivery.

- Initial DOCX engine and Typelior Open/Save As are delivered (DOCX:D0/D1).
  **DOCX:D2 is active**; preservation and file-association findings remain open.
  The [DOCX plan](#docx-docx-support-plan) owns the detailed checkboxes.
- Semantic hyperlinks remain DOCX:D4. Lists, fields, objects and later features
  cross into phase 6.1 and are implemented as vertical feature increments; they
  do not all have to be completed to qualify the initial 4.2 file profile.
- One optional host-selected AI proposal proof remains planned: snapshot-based
  proposals and ordinary commands, preview/apply/cancel, stale-write rejection
  and one compound Undo. Mature Scheme/AI/review scope remains phases 6.2 and 7.
- Initial DOCX acceptance: the declared profile survives independent-reader
  roundtrip, material omissions require explicit approval, information notices
  accurately describe retained content, and original files/destinations remain
  safe through declined/failed operations and document-replacement Undo/Redo.


<a id="shared-5-incremental-layout-and-professional-typography"></a>

## 5. Incremental layout and professional typography


<a id="shared-51-incremental-correctness-and-responsiveness"></a>

### 5.1 Incremental correctness and responsiveness

- Track changed nodes/style/font/section inputs, cache shaped paragraphs and resume
  pagination from the earliest affected boundary until continuation state stabilizes.
- Measure a 300-page synthetic document on documented hardware. Revisit the current
  flat state-vector/index storage if measured copy/lookup costs require it.
- Acceptance: incremental and fresh layouts match across edit/undo cases. Initial
  proposed target: warm local-edit p95 <= 30 ms; publish measured results rather
  than imply the target has passed. Do not block the GUI for long layout work.


<a id="shared-52-book-profile-and-reliable-pdf"></a>

### 5.2 Book profile and reliable PDF

- Add Dutch hyphenation, paragraph-wide optimal breaking, justification, mirrored
  margins, baseline rules and section constraints. Separate compatibility/book profiles.
- Validate the 138 x 221 mm EB Garamond fixture, 11 pt text/14.2 pt advance and the
  agreed first/last-baseline rule; explain the 36-baseline versus line-box geometry.
- Acceptance: fonts are embedded with selectable text; line/page results are
  reproducible with pinned inputs. Record deliberate differences from Word.


<a id="shared-6-rich-objects-advanced-structure-and-review"></a>

## 6. Rich objects, advanced structure and review


<a id="shared-61-tables-images-and-secondary-stories"></a>

### 6.1 Tables, images and secondary stories

Tables have progressed beyond the initial rectangular slice: TABLE:A/B are
delivered and TABLE:C/D/E have substantial scoped deliveries. TABLE:F now includes
the first DOCX table profile. The [table plan](#tables-table-editing-plan)
owns remaining property, pagination, interaction and interoperability gates. Image
resources exist; inline image layout/input and floating placement remain open.
The initial foundation checks below remain a record, not the current work order:

- [x] Edit text in cell stories and navigate/select within cells while preserving
  story ownership, stable IDs, range transforms and shared history.
- [x] Lay out and paint basic rectangular tables with cell text, widths, row
  heights and borders from one canonical result; verify screen/PDF geometry.
- [x] Own decoded RGBA8 image resources in snapshots/history and persist/recover them
  with bounded conditional payload v2; prior image-free v1 bytes remain unchanged.
- [ ] Lay out/paint inline images at authored dimensions before enabling image
  input/paste. Resource ownership alone does not deliver inline image editing.
- [x] Verify synthetic table insert/edit/undo through the actual app and isolated
  recovery roundtrip. Image ownership/recovery exists; layout/input remains pending below.

- [ ] Add image clipboard negotiation/insertion with owned image resources,
  history/recovery and native-paste tests once image layout is available.
- Complete the remaining TABLE:C/E/F gates; basic spans, repeated headers and
  opted-in recursive split rows are already delivered. Inline/floating images,
  anchors, text exclusion and editable text boxes follow DOCX:D7 and FLOAT:2-5.
- Add lists, columns, headers/footers, notes, fields, bookmarks, cross-references,
  TOCs/indexes and style inspection with effective values/provenance.
- Acceptance: interacting objects survive edits, pagination and undo; visual and
  semantic regression fixtures cover combinations as well as isolated features.


<a id="shared-62-reviews-attribution-and-format-profiles"></a>

### 6.2 Reviews, attribution and format profiles

- Implement anchored comments/replies and tracked text/format changes with author
  metadata, accept/reject and document comparison. Support AI attribution through
  the same revision machinery when host policy requests it.
- Extend DOCX/ODT profiles and package preservation, with explicit degradation reports.
- Acceptance: reviews/anchors survive save/reopen, cross-window edits and undo;
  unrelated source constructs are preserved where promised or loss is reported.


<a id="shared-7-programmability-and-mature-ai-co-writing"></a>

## 7. Programmability and mature AI co-writing


<a id="shared-71-scheme-and-word-like-document-objects"></a>

### 7.1 Lua-first native objects, DOCM and VBA migration

Follow the user-owned [fltk-office-object-model design v0.3](../../fltk-office-object-model/design.md).
Lua 5.4 is the first proposed binding, Scheme an optional second binding. Bind
actual engine, writer and application objects; do not create a second document
model, universal command dispatcher, reflection system or language-neutral VM.
Engine and writer retain no runtime dependency on either scripting language.

1. Establish DOCM preservation before execution or translation.
   - [ ] Admit macro-enabled main MIME/relationships and preserve original VBA project bytes, relevant package parts and content types across open/edit/save.
   - [ ] Retain DOCM identity and make any document/signature impact explicit; do not silently save a DOCM as macro-free DOCX.
   - [ ] Add pinned DOCM fixtures and actual Word open/save/behavior observations. Current macro rejection remains an open gap, not passing compatibility.
2. Expose existing native operations, headless first.
   - [ ] Reuse Lua's small open-source C API; document target/licence/build/ownership in a Make or Reuse Open Source ADR before adding a runtime.
   - [ ] Bind Document/Range/Paragraph/Table/Style and implemented review objects through their existing validation/history/revision rules; add writer/application bindings optionally.
   - [ ] Qualify UTF-8 conversion, stale handles, cancellation, macro grouping/Undo and multi-view updates. Macro recording observes successful semantic user actions separately from generic document notifications.
3. Translate VBA behavior incrementally to Lua.
   - [ ] Evaluate open-source CFB/MS-OVBA extraction/parser components; retain original project bytes and source even when conversion is incomplete.
   - [ ] Parse source into syntax/semantic structures and map Word object operations to actual native APIs; do not use regex replacement or translate arbitrary code by promise.
   - [ ] Diagnose unresolved members, references, events, UI/COM/Win32 dependencies and semantic differences. Unconverted Word behavior remains visible work, not a passed case.
   - [ ] Compare explicit safe macro scenarios in owned Word fixtures with Lua results, document changes, side effects, diagnostics and Undo. Arbitrary imported macros do not execute during ordinary open/tests.

No DOCM admission, embedded runtime, recorder or VBA translator is delivered by
the current test-inventory increment. These are execution steps in this single
roadmap; the native object-model repository retains its binding design.


<a id="shared-72-streaming-and-context-aware-ai-edits"></a>

### 7.2 Streaming and context-aware AI edits

- Add selected-range context, proposal lifecycle, cancellation and optional streaming.
  Specify history grouping and range-aware conflict handling before live chunk commits.
- Provide provider-independent host hooks without making a service/account mandatory.
  Bounded VBA migration remains a separate optional extraction/parser/translation tool.
- Acceptance: generation concurrent with user edits cannot silently lose text;
  attribution/review and undo work consistently. Declared migration subsets have tests.


<a id="shared-8-anathrion-integration-and-release-qualification"></a>

## 8. Anathrion integration and release qualification


<a id="shared-81-application-adapters-and-workflows"></a>

### 8.1 Application adapters and workflows

- Embed the reusable editor for anamneses/forms; isolate ZC4 decoding and preserve
  original bytes, IDs, encryption and SQLite compatibility. Validate synthetic fixtures.
- Connect patient/case workflows and application classifications/flower views without
  putting clinical schema logic in writer. Complete Anathrion's tr(...) separately.
- Acceptance: legacy data is not rewritten destructively; loading, editing, history
  and recovery work through the application's storage/permission boundaries.


<a id="shared-82-portability-packaging-and-maintainability"></a>

### 8.2 Portability, packaging and maintainability

- Exercise Windows/Linux/macOS progressively from early phases; finish the release
  matrix, all-open-source toolchain build, installed consumers and offline rebuild.
- Inventory source/data/font licenses, source archives, distribution size, startup
  and memory. Update architecture/API/per-source documents and ADRs in every phase.
- Acceptance: documented clean-machine build/use without proprietary SDKs or required
  services; reproducible test/benchmark evidence and a maintainable dependency set.


<a id="shared-delivery-rule-for-every-phase"></a>

## Delivery rule for every phase

Each work package ends with working code or a clearly labeled research result,
relevant synthetic tests, updated source/API/architecture documents, and an explicit
list of remaining limits. No phase is completed by changing a status label alone.
Keep dependency decisions scoped; repeat earlier tests when changes invalidate
their assumptions. Word is optional reference equipment, never an installed runtime
requirement or a reason to copy proprietary implementation into this component.

Update this roadmap in the same change as each meaningful implementation or
qualification result: refresh the date/current position, completed checkboxes,
remaining limits and evidence links. Use explicit Complete, In progress, Next,
Planned or Blocked status; describe any blocker concretely. Do not infer completion
from a prototype, a proposed API or an unmeasured percentage. Record milestone
changes below; detailed test logs stay with their owning module or results document.



<a id="tables-table-editing-plan"></a>

## Table editing plan

Status updated 2026-12-07. Turjan++ SDK 0.20.1 / writer 0.1.14. A/B are
delivered within their declared scope; C/D/E have substantial qualified increments
and F now includes initial DOCX import/export and Typelior file workflows. Broad
TABLE:1.2/1.3/2.1/2.2 gates remain open.

This chapter owns table capability/acceptance checkboxes. The shared roadmap's
**Current execution order** owns priority across table, DOCX, formatting and
floating work. Dated increments below retain their original scope; their older
"remaining" lists are delivery history, not separate current queues. In
particular, nested row fragmentation, wrap/fit and repeated headers have advanced
beyond the earlier intact-row profile.

Current cross-feature work: DOCX:D2 saved-grid and percent-width agreement use the
same TABLE:1.2/C/F geometry. The scoped rotated-navigation failure is corrected
in writer 0.1.16 / the native test boundary; broader TABLE:1.3/2.2 and main 4.1
physical/stress qualification remain open. Floating-table work follows FLOAT:2-5 and DOCX:D7;
caption numbering depends on actual inline-field layout (DOCX:D3). Preserve these
dependencies rather than implementing another geometry or numbering authority.


<a id="tables-execution-order-towards-word-level-table-workflows"></a>

### Execution order towards Word-level table workflows

This is the delivery order, not a claim of existing Word parity. Each milestone
includes engine behavior, the reusable widget API, usable controls, persistence,
Undo/Redo and reference evidence. Detailed capability checkboxes follow below.

| Order | Deliverable | Current status / completion gate |
| --- | --- | --- |
| A | Reliable basic editing | Delivered initial profile: nested tables, selections, insert/delete, column resize/distribution, first property pages, shared themes and context menus. Physical input/DPI qualification remains open. |
| B | Merge and split | **B.1 and B.2 delivered.** Spans/coverage, cell merge/refinement, span-aware bands, table split/join and bounded model/native/nested campaigns. Remaining C/E/F and broad input qualification follow the shared execution order. |
| C | Complete table/row/column/cell properties | **Row profile and shared-grid Cell width delivered.** Mixed selected-row rule/height/split, Previous/Next, sizing/margins/alignment/direction, RTL and percent grid widths. Native cell wrap/fit and default-margin inheritance are delivered; independent row-specific widths and exact Word fit/autofit reference equivalence remain open. |
| D | Borders, fill and table styles | **Initial native profile delivered.** Shared-edge borders, thickness/style/color, cell fill/patterns, five presets, header/total/first/last/banded flags and matching screen/PDF output. Native private-draft dialog and shared ribbon SVG. |
| E | Pagination and flow | Root and recursive nested auto/minimum rows, connected spans, repeated headers, per-piece alignment and whole-table keep delivered. Rotated/floating flow, anchors/text wrap, captions and broader Word equivalence remain open. |
| F | Interoperability and production qualification | Initial DOCX table import/export and Open/Save As exist. Preservation/width review gates are active in DOCX:D2; general Word pagination, semantic PDF/accessibility, physical input and measured scale remain open. Word comparisons continue per feature. |


<a id="tables-b1-completed-merged-cell-foundation-2026-12-04"></a>

### B.1 Completed: merged-cell foundation (2026-12-04)

- [x] Route logical cell addressing through the engine in selection, band edits
  and layout; exercise forward/inverse queries, invalid shape/indexes and installed SDK use.
- [x] Describe a unique owning story per logical cell and explicit row/column spans.
  Covered grid positions refer to that owner; do not duplicate ownership or delete
  hidden stories behind a cosmetic merged rectangle.
- [x] Validate complete coverage, no overlap/gaps/outside spans, stable anchors,
  nested ownership, reasonable dimensions and malformed imported data.
- [x] Merge a rectangular selection as one transaction, retaining content in authored
  order, paragraph/object/bookmark IDs and nested tables. Resolve selection closure
  when a requested rectangle cuts an existing span.
- [x] Split a cell into rows/columns, including refining the underlying grid while
  preserving the extent of other cells. Define content placement explicitly.
- [x] Extend band insertion/deletion, Tab order, text extraction and view selection
  consistently. Keep text clearing separate from deleting topology.
- [x] Add span-aware layout/ink/hit/PDF, conditional recovery and installed consumers.
  Expose Merge/Split in ribbon/context only after those paths work together.

B.1 evidence: source/installed application cases, core merge/refinement/history,
conditional v12 SQLite reopening, native Merge/Split/Cancel/readonly and separator
interaction, installed SDK consumer, independent table PDF and an observed Word
16.0.20625 ownership/content/width baseline. Vertically connected spans stay on one
page band; full split-row pagination and complete Word parity remain later work.


<a id="tables-b2-completed-table-splitjoin-and-sustained-editing-2026-12-04"></a>

### B.2 Completed: table split/join and sustained editing (2026-12-04)

- [x] Split a table at a row and join compatible adjacent tables, preserving owners,
  widths, references and an explicit intervening-paragraph/history contract.
- [x] Extend sustained model, multi-window/native and nested editing campaigns for
  current merged coverage; keep future property/pagination profiles behind these invariants.

B.2 contract: split inserts one fresh empty parent paragraph and a lower table,
retaining cell/content IDs and widths/properties. A vertical span crossing the row
boundary rejects. Join consumes only the compatible following sibling, directly
adjacent or across one empty unreferenced expendable paragraph. All current table
properties and exact preferred widths must match. Independent grid selections
follow moved owners; cross-table endpoints are inactive until reunited by Undo.

B.2 evidence: source and installed application suites **29/29** each, layout/PDF
**18/18** including actual Word 16.0.20625 split/separator-delete reference,
viewport/edit/repaint/PDF **4/4** and installed SDK consumer **1/1**. The model runs
240 mixed edits plus 40 nested split/join cycles; native tests run six body and
three nested cycles in two real shared views, with readonly/history checks.
SQLite split/join reopening uses existing records, with no format/schema change.
The Word baseline covers one horizontal-span case and records its grid
normalization; vertical clean-boundary splits are covered by engine tests. Full
physical input/DPI/platform/performance and general DOCX/Word parity remain open.

C is in progress: vertical cell alignment is delivered first at the user's request.
Row height, row/corner resizing, percent width, margins, RTL grid order and native
border/shading/preset controls are now delivered, followed by horizontal/90/270 cell text. Additional
row/cell options and professional pagination remain open.


<a id="tables-reference-and-release-gate-for-every-milestone"></a>

### Reference and release gate for every milestone

Use synthetic cases in Typelior; no engine test fixtures belong to the application
widget library. Cover ordinary/nested/unequal-width cells, partial selections,
empty/multiline text, attached objects, references and independent views. For B,
include horizontal, vertical and rectangular merges, split/remerge, boundary band
edits, Undo/Redo and reopened recovery. Compare supported output/interaction with
Word, retaining the exact input/font/version and known differences. Engine/model,
native GUI, recovery and independent PDF checks complement that comparison.

A checkbox is complete only with working implementation and recorded evidence;
a model-only increment does not count as a finished menu feature. Preserve old
checkpoint byte profiles where the model is unchanged, and reject unsupported new
payloads explicitly. Keep common CSS/icons/widgets in reusable FLTK libraries.


<a id="tables-1-reliable-structure-and-direct-manipulation"></a>

### 1. Reliable structure and direct manipulation


<a id="tables-11-insert-and-remove"></a>

### 1.1 Insert and remove

- [x] Insert body and nested tables, type/format within cells and navigate with Tab.
- [x] Insert rows/columns while retaining existing identities and undoable carets.
- [x] Delete the current row/column through table tools and the native Table menu.
- [x] Remove nested ownership/attachments and map independent view carets to the
  corresponding next/previous band; last-band deletion removes that table only.
- [x] Cover edge/middle bands, nested resources, rollback, read-only view rejection,
  history, checkpoint import and actual view cell geometry.
- [x] Add structural row/column/table selections and contextual commands, with a
  clear distinction between deleting text and deleting table structure.


<a id="tables-12-column-widths-and-resizing-first-profile-delivered"></a>

### 1.2 Column widths and resizing (first profile delivered)

- [x] Canonical preferred/automatic width model, validation, nested constraints and
  conditional compatible recovery; keep engine dimensions independent of pixels.
- [x] Use the same widths in recursive layout, hit testing, caret/selection and PDF.
- [x] Drag internal separators with resize cursor and guide-only feedback; commit one Undo
  operation at release and cancel without mutation on Escape.
- [x] Model/no-op/history/import and conditional v10 SQLite recovery checks.
- [x] Native release-only commit, Escape, readonly, automatic reset and stale-revision
  checks at multiple zooms; independent unequal/nested screen/PDF border proof.
- [x] Add precise numeric table/column width and distribution controls.
- [x] Repeat contiguous leading header rows on continuation pages, retaining one
  editable source, stable caret occurrence, appearance and recovery/history.
- [x] Keep a whole fitting table together; allow oversized tables to paginate,
  retaining headers and the preceding feasible keep-with-next chain.
- [ ] Complete remaining row/cell properties and professional flow behavior.
- [ ] Extend nested separator interaction, full DPI/physical-input, sustained
  multi-view and large-table performance qualification.


<a id="tables-13-complete-grid-and-structure"></a>

### 1.3 Complete grid and structure

- [x] Select cells/rows/columns/tables, including rectangular multi-cell selection,
  nested ownership and clear text-delete versus structure-delete commands.
- [x] Merge selected cells horizontally/vertically; retain ordered content and
  nested objects, define spans and restore exact ownership/selection on Undo.
- [x] Split a cell into rows/columns, including previously merged cells; validate
  grid coverage and content distribution instead of merely drawing extra borders.
- [x] Split a table at a row and join compatible adjacent tables, preserving stable
  references, widths/current properties and a clear intervening-paragraph/history
  contract. Leading header membership is now preserved; additional flow remains milestone E.
- [x] Insert next to selected edges and delete multiple selected rectangular bands in one edit.
- [x] Extend band commands consistently to merged/spanning cells.
- [x] Logical row heights: automatic, minimum and exact, with retained/clipped overflow.
- [x] Drag-resize rows and the whole table; native content/window sizing controls
  and equal row/column distribution. Exact Word autofit agreement remains open.
- [x] Preferred physical widths, in-flow alignment/indent and table/column scope.
- [x] Parent-relative percent widths and RTL logical grid order.
- [x] Table-level keep-together-if-possible with private draft/history/recovery.
- [ ] Remaining row/cell properties and professional flow options.
- [x] Cell vertical alignment (top/middle/bottom), independently of paragraph formatting.
- [x] Independent top/right/bottom/left cell margins, including mixed selections.
- [x] Horizontal/90/270 direct cell text, with independent nested direction,
  projected hit/selection/caret, physical arrow navigation and searchable PDF.
- [x] Per-edge border style/thickness/color, outside/inside edges and deterministic
  shared-edge resolution in both screen and PDF output.
- [x] Cell background color and patterned shading (foreground/background), theme
  handling and useful table style presets with explicit overrides.
- [x] Headless nested/independent selection and native row/column/corner gutters,
  keyboard context, menu Cancel and private property-draft/history checks.
- [ ] Full nested physical drag/keyboard selection, DPI and multi-window stress campaign.


<a id="tables-1213-sizing-and-appearance-increment-2026-12-04"></a>

### 1.2/1.3 sizing and appearance increment (2026-12-04)

Implemented in SDK 0.14 / writer 0.1.8: logical row and corner guide/release edits,
content/window/fixed sizing, equal rows/columns, percent parent widths, physical
margins, RTL grid order, shared border segments and cell shading/presets. A numeric
centimetre column edit explicitly changes width back to physical units. Cancel,
readonly and stale guards preserve history; accepted property edits are one Undo.
Recovery conditionally extends complete v14 with v15 geometry and v16 appearance,
while old default profiles retain exact bytes. Both screen and PDF share geometry.

Borders support all/outside/inside/one-side/horizontal/vertical scopes and
none/solid/dotted/dashed/double lines with independent color/width. Visual left/right
scope respects RTL. Merge hides internal segments without losing perimeter pieces;
split/refinement/bands/table split/join retain defined shared ownership. Fill/pattern
is independent of paragraphs. Grid/plain/blue/gray/green presets and appearance
flags remain separate from future repeating-page headers. Explicit fill/borders win.
The native dialog uses the shared color chooser and an illustrative canonical 3x3
preview; actual selected/nested geometry is validated privately before acceptance.

Qualification includes body/nested column separators at .75/1/1.5 zoom, row/corner
release-only edits, Escape/Undo, distribution/fitting, real modal draft/Cancel/Undo/
readonly workflows, border-only tile invalidation and native partial/full pixel
comparison. The bounded 64x16-cell campaign retains two independent editor selections
through 24 row/border/fill edits and Undo/Redo, runs three full layouts and records
CSV. One observed run: 1024 cells / 4 pages, median layout 115.1 ms, 24 edits 61.9 ms,
800x600 RGB tile 18.1 ms / 1,440,000 bytes. These local measurements do not establish
an unrestricted document-size or platform performance guarantee.

Final sizing/appearance qualification: source and installed application **32/32**
each, layout/PDF **21/21**, viewport/edit/repaint/PDF **4/4**, standalone installed
core consumer **1/1**. See QUALITY.md for artifact paths and limits.

**Sections 1.2 and 1.3 are not fully complete.** The broad professional-flow gate
remains open. RTL grid order is separate from the quarter-turn text delivered
below. Exact rows retain/clip overflow; repeating headers and split-row/floating flow remain milestone
E. Current automated zoom/native-window and existing style-pane DPI tests are not
full physical table-input/DPI qualification. No fresh live Word comparison was run
against these new properties; existing reference fixtures do not establish parity.
These limits stay here rather than moving the original completion gates away.


<a id="tables-cell-text-direction-delivered-2026-12-05"></a>

### Cell text direction delivered (2026-12-05)

SDK 0.15 / writer 0.1.9 adds horizontal, clockwise and counterclockwise direct cell
paragraph flow. Cell properties retains a private optional direction; untouched
mixed values and Cancel preserve individual owners, OK is one Undo, readonly
returns before opening. New/refined cells inherit; merge retains its surviving
owner. Nested table grids keep independent direction.

One quarter-turn frame drives renderer ink/highlight/decorations, hit/caret/selection,
reveal/context/IME and native arrow movement. Auto-fit measures the physical across
axis. Alignment positions ink without changing intrinsic size; centered blank inline
space remains part of its text column for input. These cases exposed and fixed an
alignment-dependent height and across-column hit issue during installed testing.
Conditional v17 stores complete unique cell-ID directions and rejects malformed
sets, preserving previous default byte profiles and the existing SQLite schema.

Final qualification: source/installed host **32/32** each, layout/PDF **23/23**,
viewport/edit/repaint/PDF **4/4**, standalone installed core **1/1**. Native tests
cover both directions, along/across arrows, private draft/Cancel/Undo/readonly,
actual themed selection pixels and partial/full repaint after rotation/clipping.
Independent PDF/raster checks confirm three searchable labels and their ink axes.
This native quarter-turn profile does not claim upright East Asian vertical shaping,
all OOXML textDirection modes, a new Word baseline or full physical/DPI qualification.
The original broad professional-flow gates above remain open.


<a id="tables-2-usable-table-tools"></a>

### 2. Usable table tools


<a id="tables-21-discoverable-commands"></a>

### 2.1 Discoverable commands

- [x] Contextual Table tools with insert/delete band commands and Dutch labels.
- [x] Compact insertion size grid, numeric dimensions and clear destructive scope.
- [x] Replaceable table context menu, selection-aware commands and readonly state.
- [x] Shared SVG icons in native table context menus, retaining common CSS metrics.
- [ ] Floating formatting toolbar.
- [x] Table/Column/Alternative-text pages with native controls, private drafts,
  canonical geometry validation, Cancel and one Undo on OK.
- [x] Row and Cell pages for height and vertical alignment, with private drafts.
- [ ] Remaining Row/Cell options, live visual preview and complete accessible properties/output.
- [x] Contextual table design/layout ribbon groups for borders, shading, headers,
  alignment and structural commands. Only expose functioning engine features.
- [x] Shared color chooser, consistent SVG icons, tooltips and Dutch translations
  for the delivered table controls.
- [x] Numeric centimetre table/column controls and keyboard-operable width alternatives.
- [ ] Additional unit choices and row/cell dimensions.


<a id="tables-22-visualinput-qualification"></a>

### 2.2 Visual/input qualification

- [ ] Qualify light/dark, localized labels, 100/125/150/200% DPI, narrow screens,
  physical mouse/keyboard/focus and accessibility. Synthetic callbacks are a
  useful regression boundary, not a substitute for these checks.


<a id="tables-3-professional-pagination-and-interoperability"></a>

### 3. Professional pagination and interoperability


<a id="tables-31-layout-and-files"></a>

### 3.1 Layout and files

- [x] Repeat one or more leading header rows on following pages, preserving one
  editable source and unambiguous caret/hit semantics for repeated visual content.
- [x] Split opted-in horizontal auto/minimum rows, including connected spans and
  supported recursive nested fragments, with shared screen/PDF/hit geometry.
- [ ] Complete professional split-row flow, including remaining rotated/floating
  cases and broad Word pagination/reference agreement. Earlier intact-row-only
  descriptions below are historical profiles.
- [x] Initial DOCX import/export for ordinary/nested/merged fixed-grid tables and
  the Typelior Open/Save As workflow (DOCX:D0/D1).
- [ ] Complete table-file fidelity gates: saved/percent widths (DOCX:D2), conditional
  styles, floating mappings and wider Word page-boundary comparisons. Section F
  records current file coverage; basic I/O alone does not close this gate.


<a id="tables-32-flow-placement-and-captions"></a>

### 3.2 Flow placement and captions

- [x] Ordinary in-flow tables through the canonical story/block model.
- [x] First single-page fitting floating-table profile: numeric margin position, implicit body anchor, square wrap, source-preserving drag/resize, None/Around and DOCX/recovery.
- [ ] Floating tables with explicit anchor, position,
  text wrapping, offsets, move-with-text/anchor-lock and stacking semantics.
  Reuse canonical anchor/geometry concepts without cloning table stories.
- [ ] Text flow around floating tables and stable hit/selection/draw order across
  pages; document nested-table placement restrictions and collision behavior.
- [ ] Captions above/below a table with a real sequence/numbering field, caption
  style, bookmark identity and keep-with-table behavior.
- [ ] Update numbering, cross-references and a list of tables after insert/delete,
  moves, Undo/Redo and document import/export; never bake the number into plain text.


<a id="tables-33-performance-and-durability"></a>

### 3.3 Performance and durability

- [ ] Large-table edits/scrolling, bounded caches and measured incremental layout;
  raise current authoring limits only with bounded-memory/latency evidence.
- [ ] Export semantic/tagged PDF tables and headers and qualify accessibility.
- [ ] Word reference cases for resize/merge/split/header/wrap/caption combinations,
  scripts/RTL, screen/PDF geometry and full supported DOCX roundtrips.
- [ ] Fuzz invalid topology/recovery inputs and sustained multi-window history tests.

Implementation ownership: Turjan owns table topology, deletion/history and layout;
fltk-writer exposes reusable view commands; Typelior owns menus/ribbon and recovery.
No database or GUI dependency enters the engine. Deletion adds no persisted fields.
See [architecture](ARCHITECTURE.md), [qualification](QUALITY.md) and
[decision](../../fltk-writer/docs/adr/065-table-band-deletion-and-ribbon-previews.md).


Width implementation boundary (2026-12-04): preferred twip
widths in Turjan, parent fitting and recursive nested minima, a reusable fltk-writer
separator gesture with guide-only feedback and one release commit, and conditional
host payload v10. This first slice does not mark the other table features complete.

The current grid owns one unique story per rectangular cell. Merge/split requires
an explicit span/coverage model before interface commands: never represent merged
cells by duplicating ownership IDs or by drawing over existing cells. Preserve
paragraph/object identities and map structural selections through the same atomic
history; qualify recovery/geometry before exposing those commands.


Structural/profile boundary (2026-12-04): SDK 0.10 owns cell rectangles through
tracked anchors, recursive formatting, atomic clear/replacement and multi-band
history; fltk-writer 0.1.3 owns gutter/rectangle/context gestures and themed paint.
Typelior owns native menus/ribbon and Table/Column/Alternative-text property pages.
Preferred physical width/distribution, left/center/right alignment, left indent
and title/description work. Defaults retain automatic widths. Conditional payload
v11 persists properties without changing SQLite schema or earlier byte profiles.

B.1 now implements canonical spans/coverage and merge/split transactions preserving
owned content, references and tracked selections. Native commands are exposed with
model/history/recovery/layout/GUI evidence. B.2 also delivers table split/join; full row/cell
properties, professional pagination and general Word/DOCX parity remain open.

Menu consistency correction (2026-12-04): use shared fltk-css standard themes
including shared ribbon roles (no Typelior CSS overlay), preserve the native
click/caret anchor, and supply
the Dutch distribution caption. Native regression checks cover nonzero window
origins and both mouse/keyboard paths in light/dark. This does not mark the full
DPI/physical-input matrix or Word-level table editing complete.


<a id="tables-table-layout-ribbon-presentation-2026-12-04"></a>

### Table layout ribbon presentation (2026-12-04)

- [x] Replace text-only groups with shared automatic columns and pinned SVG icons.
- [x] Group selection/properties, directional insertion, scoped deletion,
  merge/split/join and column sizing; provide explicit translated tooltips.
- [x] Use the existing native selection dropdown and shared compact-group handling.
- [ ] Complete the later design/layout actions for row/cell properties, borders,
  shading and headers as their engine milestones become available.

This is presentation of working A/B commands. It does not mark C/D/E engine
capabilities delivered. Source icon provenance and reusable layout ownership are
recorded in ADR 071; no application-specific ribbon CSS is added.


<a id="tables-word-reference-refinement-2026-12-04"></a>

### Word-reference refinement (2026-12-04)

- [x] Follow the supplied layout hierarchy: small Table actions, menu-only Delete,
  prominent upper insertion, three small insertion rows and three Merge rows.
- [x] Draw direction-specific original thin SVGs and retain theme/DPI handling.
- [x] Keep Select/Delete opening non-destructive; retain table Join in the split
  arrow/context and qualify independent primary/menu enabled state.
- [ ] Add Word's remaining row/cell dimensions, nine alignment actions, margins,
  text direction and header/data workflows through their engine milestones.

ADR 072 supersedes the earlier large Select/Properties and large Merge layout.
Unimplemented drawing/gridline/row-height controls are not cosmetic placeholders.


<a id="tables-c1-vertical-cell-alignment-2026-12-04"></a>

### C.1: Vertical cell alignment (2026-12-04)

- [x] Canonical top/center/bottom per stable cell owner; mixed selection, no-op,
  atomic Undo/Redo and independent views without changing paragraph formatting.
- [x] Reuse measured content/row geometry, including nested flows and vertical spans;
  fixed borders, correct hit/selection/caret and matching screen/PDF offsets.
- [x] Native translated Alignment ribbon group, context radio actions and Cell
  property page, private draft/Cancel and one revision-checked Undo on OK.
- [x] Conditional v13 persistence with old all-top byte profiles unchanged.
- [ ] Remaining C: row height controls/resizing, custom margins, text direction,
  relative widths/auto-fit and complete row/cell property pages.

Top is the default; visible displacement requires free cell height (for example a
taller adjacent cell). New split/band owners inherit a neighbor, merge retains the
upper-left owner, and table split/join preserve each moved cell's value. Nested
cell properties stay independent while the containing flow moves as one unit.
See [ADR 073](../../fltk-writer/docs/adr/073-vertical-cell-alignment.md).

C.1 evidence: source and installed application **30/30** each, layout/PDF **18/18**,
viewport/edit/repaint/PDF **4/4**, installed SDK core **1/1**, shared CSS contracts
**3/3** and installed CSS consumer **1/1**. Owned-window captures verify the Cell
page, bottom-aligned ink and translated light/dark table tools. Shared fltk-css
0.3.4 supplies native radio/toggle checked feedback; there is no application CSS.
Existing Word baselines remain passing; this slice does not claim a new Word
vertical-alignment comparison or full DPI/physical-input/platform qualification.


<a id="tables-c2-logical-row-heights-2026-12-04"></a>

### C.2: Logical row heights (2026-12-04)

- [x] Canonical auto/minimum/exact logical-row rules, positive twip validation,
  mixed/shared editor query, no-op/atomic history and reset to implicit defaults.
- [x] Row insertion/deletion, split/join and height-conserving grid refinement.
- [x] Content grows flexible rows; exact rows retain content and clip text/nested
  borders, hit/selection/caret/IME and ink damage to shared visible geometry.
- [x] Translated native Row page and Row height ribbon/context entry, centimetres,
  current/selected row scope and one private preflight/revision-checked Undo.
- [x] Conditional v14 recovery, preserving earlier canonical byte profiles/schema.
- [ ] Remaining C: manual row/whole-table resizing, distribution, cell margins,
  text direction, relative widths and automatic fitting.

Exact values currently measure the outer row rectangle. The Word-specific extra
bottom-padding rule and a fresh live Word reference are not claimed. Existing Word
baselines remain regression tests; an already-open Word session is left untouched.
See [ADR 074](../../fltk-writer/docs/adr/074-row-heights-and-clipped-cell-flow.md).

C.2 evidence: source and installed application **31/31** each, layout/PDF **20/20**,
viewport/edit/repaint/PDF **4/4**, installed standalone core **1/1**. Tests include
mixed row drafts, explicit selected-row scope, one-Undo/Cancel/readonly, hidden
caret context, zero-height import rejection, stable structural inheritance and
independent direct/PDF clipping. Native Row/Cell pages and localized table ribbons
have owned-window captures. Remaining manual row/whole-table drag, margins,
direction and width modes stay unchecked.


<a id="tables-repeated-table-headers-2026-12-05"></a>

### Repeated table headers (2026-12-05)

Row properties now offers Header rows (zero disables repetition), also reachable
from the table ribbon/context size controls. It edits a private Table draft,
validates merged-boundary compatibility, preflights canonical layout and commits
one expected-revision edit. Cancel/error leaves source/history unchanged.
The engine owns prefix membership and pagination; writer owns caret occurrence;
Typelior owns controls, translations and conditional v18 persistence. See engine
TABLE-HEADERS.md and writer ADR-078. No new reusable widget or dependency is added.
The icon is original MIT SVG and shares existing theme/DPI/disabled treatment.

Full row splitting, floating tables and broad physical-input/DPI qualification
remain open. Text-to-table conversion is not yet implemented.


<a id="tables-planned-text-to-table-conversion"></a>

### Planned text-to-table conversion

- [ ] Convert selected paragraphs/text to a table with tabs, commas or a custom
  separator; preview the inferred rows/columns before acceptance. Preserve UTF-8,
  formatting, references and one-step history, including malformed/uneven input.
- [ ] Expose the operation in Insert/Table controls and selection context menus,
  with Cancel, readonly, recovery and installed-consumer qualification.

Status on 2026-12-05: no conversion engine command or UI is implemented yet.


<a id="tables-next-12-flow-increments"></a>

### Next 1.2 flow increments

- [ ] Define and implement split-row fragments and cell paragraph flow constraints,
  including oversized rows and merged/nested restrictions, with one source story.
- [ ] Extend the private Row/Cell pages only for implemented constraints; qualify
  accept/Cancel, mixed values, readonly, stale revision, persistence and history.
- [ ] Continue the separate physical input/DPI/nested/multi-view/performance gate.

Repeating leading headers is a completed increment, not completion of these gates.


<a id="tables-repeated-header-delivery-evidence"></a>

### Repeated header delivery evidence

Source/installed host 33/33 each, layout/PDF 25/25, native viewport 5/5 and installed
core 1/1. Focused source/installed smoke plus viewport checks qualify the final
lookahead/caret adjustments. See [QUALITY.md](QUALITY.md#repeated-header-qualification-2026-12-05)
for test paths, exact scope and limits. New tests include complex header contents,
one editable source on three pages, six native edit/Undo cycles and independent
searchable PDF/raster checks. This checks only the specific header item above.


<a id="tables-remaining-scope-in-12-13-21-and-22"></a>

### Remaining scope in 1.2, 1.3, 2.1 and 2.2

The broad original checkboxes stay open. Their concrete remainder is:

| Section | Delivered increment | Still needed before full completion |
| --- | --- | --- |
| 1.2 | Widths, separators, row/corner size, repeat headers, keep fitting table, simple row continuations | General recursive row continuation and remaining cell/row flow constraints; broader nested physical input/performance qualification |
| 1.3 | Spans, selections, merge/split/join, appearance, direction/margins, whole-table keep | Full keyboard range extension across nested cells, professional row/cell flow and full physical multi-window/DPI campaign |
| 2.1 | Grid and exact insertion, explicit delete scope, two contextual pages, preset/flag controls, native SVG context menus and shared colors | Floating formatting toolbar; live visual Row/Cell draft preview; remaining working constraints/units; complete accessible properties/output |
| 2.2 | Four-scale light/dark size-picker native tests plus existing style-pane tests | Real OS-delivered drag/key events across nested/merged cells, focus/window transitions, narrow layouts and accessibility/contrast across the full app |

?Full nested physical drag/keyboard selection, DPI and multi-window stress campaign?
means testing the actual OS-to-FLTK-to-writer input path on nested/merged tables,
including range selection/resize, Escape and Undo at 100/125/150/200% scale, after
moving windows between displays and repeatedly editing one document in independent
views. Existing direct callbacks and FLTK event-field tests cover a useful subset;
they do not prove this complete path. Some keyboard range behavior still needs
implementation. The 1024-cell timing fixture is not a long-duration latency/memory
qualification. These distinctions are not hidden by checking the broad gates.


<a id="tables-current-delivery-checkpoint"></a>

### Current delivery checkpoint

Whole-table keep, the insertion grid/exact dialog, explicit deletion scopes,
Table layout/design pages, preset/flag controls and shared native SVG menus have
working native/recovery/history evidence. Source/installed host 33/33 each,
layout/PDF 25/25, viewport 5/5; utils 6/6 and installed 3/3; toolbar 2/2 in both
modes; CSS 3/3 plus installed 1/1. See [QUALITY.md](QUALITY.md) for precise final
run paths, visual inspection, compatibility, and remaining input/flow limits.


<a id="tables-row-pagination-priority-first-bounded-profile-2026-12-05"></a>

### Row pagination priority: first bounded profile (2026-12-05)

Prioritize row pagination before further keyboard range selection, as requested.

- [x] Define opt-in split permission, exact/minimum behavior and immutable per-cell
  continuation geometry, shared header/lookahead reservation and safe source sizing.
- [x] Implement whole-line continuation for top-aligned horizontal direct paragraphs,
  unequal font sizes, horizontal merges, repeated headers and short-cell caret hits.
- [x] Wire private Row properties, Dutch labels, history and conditional v20 recovery.
- [x] Qualify the new source/installed/native/PDF tests and record actual results.
- [ ] Extend recursive nested/vertical-span flow and center/bottom/rotated content;
  qualify against independent Word fixtures. Cell keep chains follow below.

The first profile keeps exact/header and unsupported bands intact and rejects
oversized unsupported flow explicitly. Broad 1.2/1.3/2.1/2.2 gates remain open.
See engine TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for precise semantics.

Qualification for the bounded row profile: source host **33/33**, installed host
**33/33**, layout/PDF **27/27** with final accented/soft-wrap fixture **2/2**,
native viewport **6/6** with final UTF-8-guarded continuation fixture **1/1**,
and installed standalone core **1/1**. The 1,031-line source continues over 130
pages without losing lines; its one-run timing is not a performance guarantee.
See QUALITY.md for paths, visual inspection and remaining qualification limits.
These checks complete the simple profile above, not the broad 1.2/1.3 gates.


<a id="tables-cell-paragraph-link-increment-2026-12-05"></a>

### Cell paragraph link increment (2026-12-05)

- [x] Reuse authored cell paragraph keep-next values in row continuation.
- [x] Reserve feasible chains/successor starts and two-line long-paragraph tails;
  relax impossible links before feasible keep-lines/widow constraints.
- [x] Share first-fragment reservation with repeated headers and body lookahead.
- [x] Qualify fixed-metric/PDF, two-view edit/Undo and existing recovery/source/
  installed regressions; record results in QUALITY.md.
- [ ] Continue recursive nested/vertical-span flow and other alignment/direction
  profiles, with independent reference qualification.

This completes a constraint increment, not the broad 1.2/1.3 flow gates. It adds
no duplicate row properties, API/ABI, new widget/dependency or checkpoint version.

Final cell-link qualification: source and installed host **33/33** each,
layout/PDF **29/29**, native viewport **6/6**, installed core **1/1**. The aggregate
system-font UI campaign also passed **three consecutive runs**. Its cumulative
time budget and per-operation publication checks are documented in QUALITY.md;
this is not completion of the physical-input/performance gate.


<a id="tables-nested-row-band-continuation-2026-12-06"></a>

### Nested row-band continuation (2026-12-06)

- [x] Measure direct lines/intact immediate-child bands as source-local geometry units.
- [x] Continue opted-in outer rows between child bands, repeat nested headers with
  outer headers, preserve logical child sizing and parent/child hit ownership.
- [x] Honor fitting child keep-together and paragraph links to a child start.
- [x] Add source/PDF/native/recovery cases, including atomic child spans/rotated text.
- [x] Qualify source/installed/native results and record them in QUALITY.md.
- [ ] Split recursively inside child bands, continue outer vertical spans and other
  outer alignment/direction profiles; complete physical-input/reference campaigns.

This completes a bounded part of 1.2/1.3, not those broad gates. Every child band
with its repeat prefix and parent margins must fit fresh after outer headers.
Public ABI/model/recovery v20 remain unchanged; SDK behavior patch is 0.18.2.

Nested-band qualification: source and installed host **33/33** each, layout/PDF
**31/31** plus final independent-sibling nested cases **2/2**, native viewport
**7/7**, installed standalone core **1/1**. The Row help is translated and a
pre-existing accent typo in the oversized-line Dutch error is corrected. Final
source/installed UI checks after that translation repair are recorded in QUALITY.md.


<a id="tables-connected-vertical-span-pages-2026-12-06"></a>

### Connected vertical-span pages (2026-12-06)

- [x] Continue connected outer spans between whole logical data rows, retaining
  canonical owner cursors, repeated headers and intact child row units.
- [x] Require permission for every connected row; preserve original measured heights
  while allowing physical terminal-tail/final-flexible-row growth.
- [x] Protect flowed row/corner handles and preserve complete widths during separator
  dragging when the spanning owner's start row is on an earlier page.
- [x] Add source/PDF/native/recovery qualification scenarios.
- [x] Qualify source/installed/native campaigns and record evidence in QUALITY.md.
- [x] Split an individually oversized logical row inside a connected span (SDK 0.18.5).
- [ ] Recursively split oversized child bands, extend rotated outer flow and
  physical/reference tests.

This completes a bounded part of 1.2/1.3. All connected rows must opt in, use
flexible height and have measured height that fits fresh; outer flows remain top-
aligned/horizontal. A failing fresh plan rejects explicitly without source edits.
SDK is 0.18.3, writer is 0.1.13; public ABI/model/checkpoint v20 are unchanged.

Connected-span qualification: source host **33/33**, final installed host **33/33**,
final layout/PDF **33/33**, final installed viewport **8/8** and installed core
**1/1**. The first-prefix/kept-paragraph and exact separator-bottom regressions
are included. See QUALITY.md for final artifact/log paths and source-versus-final
input-path qualification. Broad 1.2/1.3 and physical-input gates remain open.


<a id="tables-continued-cell-vertical-alignment-2026-12-06"></a>

### Continued-cell vertical alignment (2026-12-06)

- [x] Observe center/bottom behavior in four isolated synthetic Word row/span cases.
- [x] Normalize measured alignment slack and align chosen content inside each
  physical occurrence, including nested frames/headers and source-end carets.
- [x] Reuse existing cell properties, named source ownership and recovery format.
- [x] Qualify source/installed/native/PDF tests and record final evidence.
- [ ] Continue oversized logical-row/child-band flow, rotated outer content and
  full physical multi-window/DPI/reference qualification.

The short marker remains one source occurrence on its original page, matching
this Word observation. Exact fonts, minimum-row conversion and full page packing
are not certified as Word-equivalent. SDK 0.18.4 has no ABI/model/checkpoint change;
writer remains 0.1.13. Broad 1.2/1.3 and physical-input gates remain open.

Alignment qualification: source and installed host **33/33** each, layout/PDF
**35/35**, final alignment/Word-observation/Undo subset **2/2**, installed native
viewport **9/9**, installed core **1/1**, and four newly captured Word reference
cases. See QUALITY.md for artifact paths, observed scope and remaining limits.


<a id="tables-12--13--21-tall-logical-rows-and-property-completion-2026-12-06"></a>

### 1.2 / 1.3 / 2.1: tall logical rows and property completion (2026-12-06)

- [x] Continue inside an individually tall auto/minimum logical row in a connected
  vertical-span group; keep independent cell cursors and original logical height.
- [x] Conserve a minimum row height larger than the page, including empty tails.
- [x] Show mixed selected-row rules/heights/split permission truthfully; scope
  changes alone preserve source, explicit property changes apply only that field.
- [x] Add Previous/Next row and column property navigation with boundary limits.
- [x] Add Cell preferred width in cm/current-table percent, spanning selected cells
  through existing shared columns, private validation, Cancel and one Undo.
- [x] Resolve property-dialog widths from one ordinary row extent, excluding all
  repeated-header and continuation occurrences.
- [ ] Independent row-specific cell-width grids and persisted per-cell percent rules.
- [x] Native cell wrap/fit and inheritance from table-default margins (SDK 0.19.0).
- [x] Split oversized opted-in nested child bands through the existing row/span planner.
- [ ] Rotated outer flow.
- [ ] Floating tables, anchors/wrapping and full professional DOCX/Word roundtrip.
- [ ] Full physical DPI, sustained multiple OS-window and measured large-table
  qualification. Two injected shared views do not close this gate.

Row properties now expose the existing model's complete rule/height/header/split
profile. Cell width edits use the shared grid; corresponding columns in other
rows change too. Percent is evaluated against current table extent and preserves
that extent, rather than storing a separate per-cell relative preference. Unequal
overlapping selected spans reject and direct the user to Column properties.
The broad remaining-property/professional-flow checkboxes above stay open until
the explicitly listed options and production qualification are delivered.

Qualification for this increment: source and installed host **33/33** each,
layout/PDF **38/38**, installed native viewport **9/9**, installed core **1/1**.
The inspected Row/Cell screenshots and final log paths are recorded in QUALITY.md.
Engine commit 1321690 and writer ADR commit e921b66 are pushed to main.



<a id="tables-cell-options-and-live-defaults-2026-12-07"></a>

### Cell options and live defaults (2026-12-07)

- [x] Store cell wrap/fit/inherit-margins policy on the unique cell owner.
- [x] Resolve live owning-table defaults consistently in sizing, flow and validation.
- [x] Materialize visible padding on opt-out; keep nested table defaults independent.
- [x] Expose Options and Default cell margins subdialogs with mixed-state preservation,
  explicit side masks, private preflight, outer Cancel and one Undo.
- [x] Derive fitted inline glyph/caret/cluster geometry without rewriting source/font height.
- [x] Preserve explicit LF, use no automatic breaks for no-wrap/fit and clip no-wrap ink.
- [x] Add conditional v21 persistence and retain v1-v20 byte profiles where representable.
- [ ] Qualify exact Word character-spacing/autofit rules and general DOCX mapping.

SDK is 0.19.0 and writer is 0.1.14 after public model/layout extensions; rebuild
all static consumers. Native fitting scales outlines/advances per explicit source
line. This is not a claim of exact Word tracking behavior. Full source stays in
the document; PDF may omit hidden glyphs outside a no-wrap clip. Independent
row-specific widths, recursive oversized child bands, floating flow and physical
DPI/sustained multiple OS-window qualification remain separate open gates.

Cell-option qualification: final source and installed host **33/33** each,
layout/PDF **40/40**, installed viewport **9/9**, installed core **1/1**. Exact
logs and inspected artifacts are recorded in QUALITY.md. Engine 7bb77ee and writer
0657f29 are pushed to main; broad Word/DOCX and physical-input gates stay open.


<a id="tables-word-policy-reference-and-architecture-review-2026-12-07"></a>

### Word policy reference and architecture review (2026-12-07)

- [x] Capture eight hashed synthetic fixed-width cell probes with Word 16.0.20625.
- [x] Verify source text in resaved owned copies and retain reviewed observations.
- [x] Match observed multi-cluster short-fit expansion through spacing rather than glyph stretching (SDK 0.19.1).
- [x] Add offline native/PDF policy comparison, independent of installed Word.
- [x] Record current architecture and compatibility diagrams/status.
- [ ] Complete fixed-width/automatic noWrap/autofit equivalence, exact fonts/metrics,
  single-cluster/tab expansion and general DOCX mapping.

The native no-wrap option remains strict and differs from the observed fixed-width
Word case. That mismatch is reported by the regression test and does not count as
Word parity. See ARCHITECTURE-STATUS-2026-12-07.md and QUALITY.md for evidence.


<a id="tables-recursive-nested-row-fragmentation-2026-12-07"></a>

### Recursive nested-row fragmentation (2026-12-07)

- [x] Reuse the same planner after reserving enclosing effective margins/headers.
- [x] Preserve canonical UTF-8 bytes, IDs, logical heights and per-piece geometry.
- [x] Cover two/three levels, connected child and parent spans, 60/600 source lines,
  nested headers, innermost hits, selection and source edit/Undo.
- [x] Check independent searchable PDF and bounded direct/Poppler raster ink.
- [x] Edit continued child text/repeated headers through two shared native views;
  resize the child columns at 75/100/150 percent with one Undo and no parent edit.
- [x] Capture two isolated synthetic Word cases, hash inputs/resaved copies/PDFs
  and retain an offline gate with explicit header-policy differences.
- [ ] Global/Word-optimal packing, rotated/floating flow, independent row grids,
  general DOCX roundtrip and physical DPI/sustained OS-window qualification.

Every row in a split connected band opts in. Unsupported exact/header/rotated
profiles reject without source mutation. The model/API/checkpoint do not change;
SDK 0.19.2 is a behavior patch and requires static consumers to rebuild. Child
fragments are prepared conservatively: partial pages can retain unused space.
Word 16.0.20625 preserves all probe text but does not repeat nested headers on
each data page. Native deliberately retains its all-level repeat policy.
Broad 1.2/1.3 and physical 2.1 gates remain open. See QUALITY.md for final evidence.

Final nested-row qualification: source and installed host **33/33** each,
layout/PDF/reference **45/45**, installed native viewport **10/10**, installed
core **1/1**, engine contracts **1/1**, renderer-free layout **2/2**. Engine
f5d5505 and writer ADR b9333ef are pushed. QUALITY.md retains the earlier
intermittent rotated-navigation failure, diagnostic run and final complete logs;
it is not claimed as a resolved production defect.


<a id="tables-docx-corpus-preparation-2026-12-07"></a>

### DOCX corpus preparation (2026-12-07)

- [x] Inspect existing reference corpora and actual tests/scorers at pinned revisions.
- [x] Separate schema/relationship, semantic roundtrip, visual Word and editing evidence.
- [x] Record per-source licence/provenance constraints and a small-corpus reuse recommendation.
- [ ] Admit a 30-document smoke manifest with per-file hashes/notices and expected outcomes.
- [ ] Connect production DOCX import/export/reimport and optional external validation.
- [ ] Run the admitted corpus and publish per-feature compatibility results.

See [the corpus review](DOCX-COMPATIBILITY-CORPORA.md). Native layout passes and upstream benchmark rankings are not Typelior DOCX compatibility scores.


<a id="tables-shared-floating-placement-foundation-and-corpus-stage-1-2026-12-07"></a>

### Shared floating-placement foundation and corpus stage 1 (2026-12-07)

- [x] Reuse existing anchored image/text-frame stories, including ordinary table content.
- [x] Add SDK 0.19.3 atomic anchor/geometry edit; preserve identities, pixels and linked flow.
- [x] Qualify invalid/cyclic proposals, no-op, Undo/Redo, installed SDK and unchanged recovery fields.
- [x] Integrate the first three pinned external DOCX fixtures and an integrity/path/expectation guard into optional host CTest.
- [ ] Common floating physical placement/text exclusion, table pagination and native handles/controls.
- [ ] Word anchor/tblpPr import/export and per-feature semantic/visual compatibility scores.

See [the floating-unit plan](#floating-floating-units-shared-foundation-and-delivery-plan) and [corpus setup](../tests/corpora/README.md). Current layout still explicitly rejects anchored objects; this is a model/test foundation, not completed floating-table UI. Existing in-flow table rendering is unchanged.


<a id="tables-f-docx-table-interchange-status-2026-12-07"></a>

### F. DOCX table interchange status (2026-12-07)

Milestone F is no longer empty: the engine reads and writes tables in DOCX
(SDK 0.20.1) and Typelior opens and saves them. The ordered plan for the whole
format is [DOCX chapter](#docx-docx-support-plan). This section lists what the table profile
covers today, so the remaining Word-level gaps stay explicit. It describes the
fixed-grid profile only; nothing here claims Word pagination or visual equivalence.

| Table feature | Import | Export | Status |
| --- | --- | --- | --- |
| Column grid (`tblGrid`), `gridSpan`, `vMerge` | yes | yes | Unique owners; merged tables up to 64 rows |
| Nested tables | yes | yes | Up to 16 levels; export adds the empty tail paragraph Word needs |
| Preferred width: dxa, percent, automatic | yes | yes | Percent resolution 1/50; odd values reported on export. **Open:** Word measures percent against the text width plus cell-margin overhang (grid +2.4% in a 2026-12-07 capture); the engine measures against the text width |
| Left indent, alignment, right-to-left | yes | yes | Word ignores indent on non-left alignment (reported on export) |
| Cell margins (table and cell) | yes | yes | Negative margins and non-dxa units reported |
| Borders: single, double, dotted, dashed | yes | yes | Eighth-point rounding reported as information |
| Cell shading and patterns | yes | yes | Theme fills normalized to RGB (information) |
| Vertical alignment, text direction | yes | yes | Unknown values reported |
| Row height rules, row splitting | yes | yes | Header rows must be a leading prefix |
| Header rows, `tblLook` flags | yes | yes | Conditional table styles are not applied |
| Caption and description | yes | yes | Accessibility metadata |
| `noWrap`, `tcFitText` | yes | yes | Known layout difference remains: Word wraps a fixed-width `noWrap` cell |
| Autofit layout | frozen | fixed | **Information:** the saved grid is kept; content-based resizing is not re-evaluated |
| Theme colors (borders, shading) | RGB fallback | RGB | **Information** |
| Floating tables (`tblpPr`, `tblOverlap`) | reported | n/a | Needs floating placement ([plan](#floating-floating-units-shared-foundation-and-delivery-plan)) |
| Negative table indent | reported | n/a | Model and layout require a non-negative indent |
| Conditional table styles (`tblStylePr`), style-defined formatting | reported | n/a | Needs the style system (DOCX-PLAN D9) |
| Row-specific alignment, independent row grids | reported | n/a | Shared grid only; matches the open "row-specific widths" item |
| Border conflicts between neighbors | reported | n/a | Word's full precedence rules are not implemented |
| Whole-table keep | n/a | reported | Needs paragraph-chain mapping |

Evidence: the Typelior `tests/docx` suite round-trips merged, nested and bordered
tables through an independent ZIP/XML reader, opens a Word-resaved copy, and runs
three pinned LibreOffice fixtures: `tablePreferredWidth` now imports strictly (with
the autofit notice), `table-cell-margin` stops on its negative indent and
`table-floating` on `tblpPr`, as intended. The remaining gates for F are floating
tables, row-specific grids, conditional styles, Word pagination agreement and the
larger corpus.


<a id="formatting-formatting-dialogs-delivery-plan"></a>

## Formatting dialogs: delivery plan

Status aligned 2026-12-07. This is the detailed formatting chapter for phases 4.1/5.2 of the
[writer roadmap](#shared-implementation-roadmap--three-levels). Word screenshots supplied by Hans
are the interaction/layout reference; matching labels alone is not functional parity.


<a id="formatting-1-native-appearance-and-dutch-operation"></a>

### 1. Native appearance and Dutch operation


<a id="formatting-11-consistent-composition"></a>

### 1.1 Consistent composition

- [x] Compact Font and Paragraph pages: 13px dialog text, 24px ordinary fields,
  22px effect rows, smaller margins and bounded previews.
- [x] Keep native Fl_Tabs/Fl_Choice/Fl_Input/Fl_Browser/Fl_Spinner behavior.
  Reuse independent font/color/tri-state controls rather than inventing replacements.
- [x] Correct inactive tabs in fltk-css: FLTK draws each inactive tab with its
  page's selection_color. Page chrome must not inherit the blue selection accent.
- [x] Native browser text uses resolved CSS fonts/sizes/colors as well as captions.
- [x] Redraw the amount caption's parent when switching line-spacing units; remove
  stale label pixels rather than drawing a shorter caption over them.
- [ ] Qualify keyboard/screen-reader behavior, focus order and full 100/125/150/200%
  dialog captures, including narrow screens and long localized text.
- [ ] Finish Word-like preview framing/sample typography and the common default-action
  appearance. This delivery does not claim Windows-native or pixel-identical controls.


<a id="formatting-12-language"></a>

### 1.2 Language

- [x] Ship a built-in UTF-8 Dutch catalog through the existing tr(...) boundary.
- [x] Choose English/Nederlands from View/Language (Beeld/Taal); remember the choice
  in host preferences. Ordinary first startup defaults to Dutch; smoke stays English.
- [x] Reload menus, ribbon labels/tooltips, font chooser captions, styles pane and
  status without changing document state, layout, selection or history.
- [x] Open Font/Paragraph/Tabs/style dialogs in the chosen language; pass the same
  translator to color pickers. Unknown messages fall back to their English IDs.
- [ ] Complete the translation audit for less common errors, separate shared-window
  captions, illustrative preview text and future commands. Native FLTK-owned alert
  button captions are not all routed through the application's translator yet.
- [ ] Add plural-aware messages and gettext catalog tooling when more languages or
  external translation editing justify it. Translator injection remains available.


<a id="formatting-2-functional-paragraph-parity-engine-first"></a>

### 2. Functional paragraph parity, engine first


<a id="formatting-21-pagination-rules-initial-profile-delivered"></a>

### 2.1 Pagination rules (initial profile delivered)

- [x] Add canonical keep-with-next, keep-lines and widow/orphan properties, with
  optional style patches, inheritance, validation, atomic editing and Undo/Redo.
- [x] Define widow/orphan minimum lines and fallback behavior for paragraphs/chains
  taller than a page. An explicit page break wins; oversized content must still progress.
- [x] Implement pagination over shared line boxes, including chains, spacing,
  first-page/last-page edges, empty paragraphs, explicit breaks and table interactions.
- [x] Extend host checkpoint encoding conditionally; preserve historical payload
  readers and reject unsupported future payloads. SQLite schema is not the engine API.
- [x] Test core semantics, body/table geometry, caret/selection and screen/PDF output,
  then expose working tri-state controls in Text flow. Do not add inert checkboxes.
- [x] Compare seven synthetic reference cases with Word on a dedicated capture run.
- [ ] Extend qualification to glyph geometry/font resolution, contextual/complex
  paragraph/table layouts and full DOCX roundtrip.


<a id="formatting-22-remaining-paragraph-and-tabs-behavior"></a>

### 2.2 Remaining paragraph and tabs behavior

- [x] Contextual spacing (same-style paragraphs) across model, inheritance,
  native direct/style UI, recovery, body/cell/rotated/fragment flow and strict DOCX
  (SDK 0.23). Preserve absent/inherit versus false; before/after amounts remain
  authored. Unrelated boundaries retain the basic additive profile. The legacy
  reverse-in-tables setting and full Word spacing compatibility remain open.
- [ ] Mirrored indents and outline navigation. Outline metadata itself is already
  preserved through canonical state/DOCX/recovery (SDK 0.21).
- [ ] Right/center/decimal/bar tab stops and leaders, in the engine and nested Tabs editor.
- [ ] Tie no-hyphenation and line-number suppression to actual implemented systems.
  Text-box wrapping is a separate context-specific object-layout feature.
- [ ] Implement document/template defaults with explicit scope and persistence before
  adding a functioning Set as default action. Keep document defaults separate from
  the private style draft's Use base formatting/Keep existing operation.


<a id="formatting-3-complete-character-formatting-and-qualification"></a>

### 3. Complete character formatting and qualification


<a id="formatting-31-font-and-advanced-typography"></a>

### 3.1 Font and advanced typography

- [x] Family/style/point-size lists, text/underline colors and underline samples;
  effects arranged in the requested three columns. Highlight stays on the ribbon.
- [x] Canonical scale/tracking/baseline raise/kerning and inherited tri-state effects.
- [ ] Qualify all effect combinations and exact underline semantics against Word,
  including mixed selections and explicit reset of inherited values.
- [ ] Bring advanced numeric controls/kerning interaction closer to Word while retaining
  the explicit distinction between inherited policy, font default and disabled kerning.
- [ ] Add real OpenType feature properties, shaping, DOCX mappings and tests before
  exposing ligature/figure/style-set/contextual-alternate controls.


<a id="formatting-32-release-evidence"></a>

### 3.2 Release evidence

- [x] Native CSS contracts for tab pages/browser text and native Font/Paragraph smoke
  in English/Dutch and both palettes; verify translated Cancel has no authored effects.
- [ ] Full visual matrix, accessibility and performance gates for large documents.
- [ ] Full DOCX roundtrip and Word reference qualification; existing engine fixtures
  establish our contract, not equivalence to every Word property.

Current ownership and limitations are in [ARCHITECTURE.md](ARCHITECTURE.md).
Concrete dialog behavior is documented beside
[Paragraph](../src/paragraph_properties.cpp.design.md),
[Font](../src/style_properties.cpp.design.md) and
[Presentation](../src/presentation.h.design.md).

The initial 2.1 profile uses a two-line widow/orphan minimum, intact outer table
rows and deterministic oversized-content fallback. Conditional payload v9 retains
legacy-only byte profiles. Full Word/table-row parity and incremental large-book
performance are not established. Remaining paragraph work is 2.2 contextual spacing, mirrored indents/outline
and richer tab stops; broader Word/typography qualification remains open. The
current table priority is recorded below.


<a id="formatting-delivered-ribbon-increment-2026-12-03"></a>

### Delivered ribbon increment (2026-12-03)

- [x] Render ribbon style names from real resolved styles, including color/font/
  effects and inheritance/history updates; retain cached images during typing.
- [x] Reuse the canonical styles-table preview renderer and existing GalleryItem API.
- [ ] Complete general gallery/DPI/accessibility qualification.

The shared roadmap's **Current execution order** sets the next priority. Existing
FMT:2.2 and FMT:3.1 gaps stay open. DOCX:D9/D10 must reuse these same character,
paragraph and style properties with shared layout and recovery; file mappings do
not create another formatting implementation. Table-specific properties remain in
the table chapter, and text-frame wrapping follows the floating chapter.


<a id="floating-floating-units-shared-foundation-and-delivery-plan"></a>

## Floating units: shared foundation and delivery plan

Updated 2026-12-07. Model foundation delivered; floating layout and native UI are
not yet delivered. This distinction is essential: current layout_document still
explicitly rejects anchored objects instead of silently omitting their content.

The shared roadmap's **Current execution order** sets cross-feature priority.
FLOAT:1 is delivered; FLOAT:2-5 remain open. DOCX:D7 owns the file mappings for
these same objects, while the table chapter owns table content/flow inside them.
Inline image layout is a separate earlier DOCX:D7/main 6.1 slice and does not
require completion of floating exclusion or floating-table interaction.


<a id="floating-existing-authority-reused"></a>

### Existing authority, reused

AnchoredObject already identifies a stable collapsed bookmark and FrameGeometry
(x/y offsets, width/height in twips, none/square wrap and z_order). Images retain
immutable decoded pixels. A text frame owns a Story of ordinary paragraphs and
tables; linked text frames share that story. Existing validation catches ownership
cycles. Existing host checkpoints already store all these values.

```mermaid
flowchart LR
    A[Collapsed bookmark] --> B[AnchoredObject and FrameGeometry]
    B --> C[Immutable image pixels]
    B --> D[Text-frame Story]
    D --> E[Paragraphs and tables]
    F[set_object_placement] --> G[Private candidate validation]
    G --> H[Atomic snapshot and history]
    H --> I[Existing checkpoint codec]
    H -. pending .-> J[Common object placement and text exclusion]
    J -. pending .-> K[Shared PDF, paint and hit geometry]
```

SDK 0.19.3 adds Edit::set_object_placement(id,anchor,geometry) for images and text
frames. It reuses existing anchor/geometry/structure validation, preserves content,
pixel resources and linked-flow identities, and does not add a new object hierarchy
or duplicated table model. A table-containing frame is one useful canonical case;
it is not a claim that every Word floating table is serialized as a text box.

The command constructs and validates a private candidate before replacing the edit
draft. Even callers catching invalid proposals inside Document::edit retain the
previous valid draft. Identical placement is a no-op; one history step restores
anchor and geometry together. Footnotes reject this command because their placement
belongs to note flow. No public type layout or checkpoint version changes.


<a id="floating-ordered-increments"></a>

### Ordered increments

1. Canonical placement and persistence.
   - [x] Reuse FrameGeometry/anchored ownership for images, text and table-containing frames.
   - [x] Add atomic reanchor/move/resize/wrap/z-order command with no-op and cycle validation.
   - [x] Qualify immutable pixels/content/linked IDs, Undo/Redo, caught failures and recovery.
2. Common physical placement and text flow.
   - [ ] Resolve actual anchor paragraph geometry and page/margin/paragraph reference frames.
   - [ ] Specify move-with-text, fixed-page placement, distances to text and overlap policy.
   - [ ] Start with a bounded top/bottom exclusion profile, then shared square exclusion intervals.
   - [ ] Define deterministic page overflow/anchor reflow behavior without unbounded layout loops.
3. Table content within floating placement.
   - [x] Reuse existing table measurement, cell ownership, borders and inner hit geometry for fitting margin-relative body floats.
   - [ ] Define fitting/oversized floating tables, fragmentation, repeat headers and nested limits.
   - [x] Preserve real body blocks and cell identities through preflighted move and None/Around property edits.
4. Display and native editing.
   - [x] First fitting-table profile shares the existing canonical rows/cells/lines between rendering, hit/selection and painting.
   - [ ] General shared object damage/geometry beyond the qualified fitting-table profile.
   - [x] Host modeless toolbar, None/Around properties and reusable corner click/move/resize; one Undo per accepted drag.
   - [ ] Qualify keyboard, contextual actions, independent views and physical input/DPI.
5. Word exchange and reference gates.
   - [x] Cache and qualify the first pinned external floating-table DOCX package.
   - [x] Numeric margin-relative fitting body tables roundtrip through real w:tblpPr and recovery v39.
   - [ ] Extend the remaining Word table anchor modes and drawing/text-box mappings.
   - [ ] Preserve relative positioning, text distances and non-overlap semantics in DOCX roundtrip.
   - [ ] Compare source, geometry and PDF output with owned, qualified Word captures.

The top/bottom profile is a planned next increment, not a current Wrap enum value.
FrameGeometry currently uses paragraph-content-origin offsets only. Importing
Word page/margin references or text distances requires an explicit model/codec
extension rather than pretending those values are already represented.


<a id="floating-first-external-cases"></a>

### First external cases

The three pinned LibreOffice files in tests/corpora cover cell default margins,
preferred width and floating placement. The floating fixture has w:tblpPr with
text-relative vertical anchoring, distances of 142 twips and tblOverlap=never.
Those observed OOXML properties establish useful future requirements. Current
fixture-admission checks verify bytes/package/XML properties. The subsequent
engine DOCX suite now calls the importer: floating-table placement reports
unsupported; explicit approved partial conversion is separately checked. That is
not a passing floating-table layout or Word-fidelity result.

Tables must retain their canonical structure and direct table-specific export
semantics. A frame cannot be substituted for an image of a table, and a Word
floating table cannot simply be rewritten as a text box and called equivalent.
The selected native representation is subject to the actual import/export profile.


<a id="floating-ownership-performance-and-verification"></a>

### Ownership, performance and verification

Turjan++ owns authored placement and future layout. Writer consumes shared geometry
and owns interaction; Typelior owns commands/dialogs, recovery and corpus equipment.
The candidate graph copies metadata and shares immutable paragraphs/pixels. This
simple validation path is for accepted edits, not a revision per mouse movement.
Future drag preview must remain private and publish one final validated edit.
Large-document performance has not been newly qualified.

See QUALITY.md for focused source/installed/recovery/corpus results and writer
ADR 092 for the Make or Reuse Open Source decision. Full floating support and
floating-object DOCX mapping remain open; initial ordinary-document DOCX I/O exists.


<a id="docx-docx-support-plan"></a>

## DOCX support plan

Updated 2026-12-07. Turjan++ SDK 0.20.1, fltk-writer 0.1.14, Typelior development
preview. This plan orders the work from "a useful strict subset" to "documents from
Word open and save without surprises". Checkboxes describe delivered behavior;
unchecked items are open. It does not claim general Word compatibility, and no
percentage of "DOCX support" is reported: file structure, semantic content, layout
agreement and editing are separate gates ([QUALITY.md](QUALITY.md)).

Shared roadmap: [4.2](#shared-implementation-roadmap--three-levels). Engine contract:
[DOCX-PROFILE.md](../../turjan-docengine/docs/DOCX-PROFILE.md). Decision:
[ADR 093](../../fltk-writer/docs/adr/093-docx-interchange-component.md). Table
specifics: [table plan, section F](#tables-f-docx-table-interchange-status-2026-12-07).
Corpora research: [DOCX-COMPATIBILITY-CORPORA.md](DOCX-COMPATIBILITY-CORPORA.md).


<a id="docx-principles"></a>

### Principles

- **The canonical model leads.** OOXML is mapped onto Turjan++'s model, never the
  other way round. A feature enters the DOCX profile only after the model, layout,
  PDF output and editing of that feature exist; otherwise a file would import into a
  document the engine cannot lay out (`layout_document` rejects fields and anchored
  objects today).
- **Strict by default, explicit about loss.** An unsupported feature stops an
  import or export with a structured report. A host may continue with omissions only
  after the user has seen the report. Nothing is dropped silently.
- **Information versus unsupported.** A difference is *information* when the visible
  result is preserved and only a behavior or a link is lost (frozen autofit widths,
  theme colors normalized to their RGB fallback, character styles flattened into
  direct formatting). It is *unsupported* when content or visible formatting would be
  lost (lists, hyperlinks, headers, images, fields, comments, floating tables).
- **Bounded and offline.** 64 MiB packages, no DTD, no network, no macro execution,
  external relationships are never followed. Imports are fuzzed and run under
  AddressSanitizer.
- **Make or Reuse Open Source.** Reuse pinned MIT pugixml and miniz; document
  semantics stay ours. External corpora and validators are test equipment only.


<a id="docx-delivered-state"></a>

### Delivered state

| Area | Import | Export | Notes |
| --- | --- | --- | --- |
| Package, limits, hostile input | yes | yes | OPC/ZIP/XML, mutation test, ASAN |
| Text, tabs, soft breaks, Unicode | yes | yes | UTF-8 canonical |
| Character formatting | yes | yes | font, size, weight, effects, color, highlight, spacing, scale, position, kerning |
| Character styles | flattened | n/a | informational; no character-style model yet |
| Paragraph formatting | yes | yes | alignment, indents, spacing, line spacing, tabs (left), keeps, page break, widow |
| Paragraph styles | yes | yes | base/next, resolved inheritance |
| Tables | yes | yes | nested, spans, borders, shading, rows, headers, margins; see table plan |
| Bookmarks | yes | yes | same-story ranges |
| Page setup | one section | one section | size and margins |
| Hyperlinks | yes | yes | semantic UTF-8 ranges, external/bookmark targets, tooltip; host editing and explicit activation |
| Simple lists | yes | yes | level-zero positive decimal/Unicode bullets; derived labels and independent counters |
| Fields, chapter numbering | reported | reported | inline fields/multilevel and style-linked numbering remain open |
| Headers/footers, sections, columns | reported | n/a | no model |
| Images, text boxes, floating tables | reported | reported | no layout |
| Footnotes, comments, revisions | reported | reported | no complete model |

Open and Save As DOCX are available in Typelior since 2026-12-07 (below).


<a id="docx-step-0-and-1-foundation-and-workflow-delivered"></a>

### Step 0 and 1: foundation and workflow (delivered)

- [x] D0 Bounded strict OPC/ZIP/XML import and export, structured reports, cancellation,
  deterministic output, Word 16.0.20625 open/save check, mutation and ASAN campaigns.
- [x] D1 **Open/Save As DOCX in Typelior.** File menu: *Open DOCX...* (Ctrl+O), *Save*
  (Ctrl+S, active once a path is known), *Save as DOCX...* (Ctrl+Shift+S). Native file
  chooser, last folder remembered, Dutch and English.
  - Opening replaces the working document as **one undoable edit**
    (`Edit::replace_document`, imported identities start at the ID frontier through
    `DocxOptions::first_id`). Undo restores the previous document and selection; a
    non-blank document asks for confirmation first. Recovery, the shared layout and all
    views keep working through the same document.
  - Unsupported content: a dialog lists the features by code, with counts and examples,
    and asks whether to continue without them. Declining changes nothing. The status
    line records the file name and how many features were left out.
  - Saving exports one immutable snapshot, writes a temporary sibling and renames it
    over the destination, so a failure never leaves a truncated file. The title shows
    the file name and an asterisk for changes since the last open or save.
  - Limits: import and export run on the GUI thread (bounded, but a very large file
    stalls the window); the DOCX path is not remembered across sessions because the
    working document is restored from the recovery store; no recent-files list,
    drag-and-drop, command-line open or document properties. Closing does not warn about
    changes not yet saved to the DOCX: the working document stays in the recovery store and
    the title asterisk shows them.


<a id="docx-work-packages-and-shared-dependencies"></a>

### Work packages and shared dependencies

D0-D14 are stable work-package IDs. The shared roadmap's **Current execution
order** determines priority: D2 correctness first, then table-width/input reliability
and remaining D2 usability; hyperlinks (D4), lists (D5) and inline fields (D3)
follow as complete feature increments. D6 needs D3 for page fields. D7's inline
image slice precedes floating placement; it does not wait for every floating
feature. D9/D10 reuse the formatting work, and table mappings reuse the table
model/layout. D12 loss/preservation policy is an early design constraint; D13
qualification grows with every increment.

Each package has scoped engine, host, recovery and independent XML/reference
gates. Keep a required Word-comparison gate pending when no capture exists;
normal builds/tests do not require Word. A model-only result must not close a
complete native/file feature, and a passing file roundtrip does not establish
pixel/pagination equivalence.


<a id="docx-d2-real-document-usability-in-progress"></a>

### D2 Real-document usability (in progress)

The 2026-12-07 review exposed four missing correctness gates. They are now
qualified in SDK 0.20.2 / the current host; broader D2 usability remains open.
See [ADR 094](../../fltk-writer/docs/adr/094-replacement-notifications-and-docx-preservation.md)
and [QUALITY](QUALITY.md) for the actual scope and evidence.

- [x] Require Save As after Undo/Redo crossing Open's replacement boundary.
  Change::document_replaced survives grouped history and all observer routes;
  ordinary adjacent Undo/Redo retains the association. Successful Open associates
  its new path after publication. Save also rejects a changed snapshot after
  modal omission approval, before touching the destination.
- [x] Preserve saved equal/narrow autofit grids, including nested tables. The
  former 2000-to-9026-twip case now retains 2000; narrow fixed tables retain their
  grid too. Only fixed automatic columns that already fill their parent use the
  canonical equal-width shorthand.
- [x] Classify theme-color normalization as information only with explicit RGB.
  Ink, underline, borders and cell/run shading share the rule. Automatic/missing
  fallback rejects strictly and remains an unsupported notice after approved
  partial import; malformed RGB rejects even in partial mode. Theme resolution
  itself is still open.
- [x] Add source/installed XML regressions, grouped/ordinary replacement events,
  stale modal Save protection and native filename/Save-As/direct-Undo checks.
  A dedicated serial DOCX smoke stage complements the unchanged wider campaign.

- [x] Treat frozen autofit tables, theme-relative colors (ink, borders, shading) and
  character styles as information, because the visible result is kept. Autofit tables
  keep Word's last saved grid; later content-based resizing is not re-evaluated.
  Character styles are flattened along their `basedOn` chain. The review gates
  above qualify the preservation claim for autofit grids and RGB fallbacks.
- [x] SDK 0.21: preserve heading/body outline in styles, DOCX, Undo and conditional
  checkpoint v22; distinguish explicit body override from inherited heading.
- [x] Require Save As after approved omissions, retain original bytes, classify
  legal fixed negative margins and omitted-grid rows as unsupported.
- [x] Explicit local five-pair DOCX/PDF campaign with two semantic reopen cycles,
  recovery and line geometry; minimized owned rotated-cell and mouse regressions.
  One admitted sample is stable, four exceed the profile. See delivery/evidence.
- [x] SDK 0.22.1: share direct top-aligned rotated paragraph frames, reflow them
  inside larger resolved peer/span rows and use the same columns for content-fit.
  Seven production-DOCX/native-PDF cases retain actual Word column-break controls
  plus explicit geometry deltas; strict reopen preserves frames and baselines.
- [x] SDK 0.22.2: compact direct top-aligned single automatic rows when the
  one-line-height trial has no overflow. A source-hashed owned Word short input
  matches five columns; long/narrow content retains bounded flow. Explicit
  minimum/exact, counterclockwise, strict DOCX reopen and visible-column keyboard
  checks retain their separate contracts.
- [ ] Match the supplied Word rotated-cell auto-height and resulting page flow;
  equal page totals and stable native roundtrips do not establish Word parity.
- [ ] Readable report: map the ~60 report codes to localized one-line descriptions;
  show information notices after opening, not only omissions.
- [x] Modern percentage-width basis (SDK 0.20.3): layout and DOCX share the full
  containing text extent, before table indent and without cell margins. Export
  explicitly writes compatibilityMode 15. Seven Word control probes show the
  earlier +2.4% expansion belongs to default/legacy mode 12, not modern Word.
  Eleven actual engine-DOCX/native-PDF captures cover alignment, indent, zero/wide
  margins, fractional/full widths, nesting and a physical-width control. Parent
  resize and Undo are also tested. Retained comparison names the remaining gaps.
- [ ] Exact outer-border width/origin agreement and legacy percentage layout.
  Current bordered Word grids differ by up to 10 twips (0.5 pt); exact per-case
  text-origin deltas are retained. Legacy/default/unknown-mode percentage imports
  now require an explicit unsupported decision; approved conversion uses modern
  semantics. These gaps are not a completed full-Word table-width gate.
- [ ] Missing fonts: report a family that is not installed and the substitute.
- [ ] Complete settings that change layout (`w:settings` compatibility flags,
  default tab stop, even/odd) read or reported explicitly. SDK 0.20.3 reads only
  compatibilityMode for percentage-table coverage and exports mode 15; it does
  not imply full settings support.
- [ ] Background import/export with progress and cancel (stop token, immutable
  snapshot), so large files never block the window.
- [ ] The 30-document smoke manifest from the corpora plan, with a per-feature
  pass/unsupported/information report instead of one score.


<a id="docx-evaluation-target"></a>

### Evaluation-document acceptance target (2026-12-09)

The private supplied evaluation document is the current driver. Its generic local
snapshot manifest lives at build/evaluation-compatibility/source.json; the original
is read-only. Private text, URLs, media and filenames are never checked in.

1. Main text and semantics.
   - [x] Inventory: 40 body paragraphs, 2932 body text characters, 12 list
     paragraphs, two mail hyperlinks, one endnote reference.
   - [x] Existing signed indents and contextual spacing support.
   - [x] Qualify hyperlinks across canonical edits, strict DOCX, recovery,
     native activation/editing and the actual local targets (D4, 2026-12-09).
   - [x] Numbering/bullets: the actual single-level decimal and bullet instances,
     with live counter/label layout, indentation, edit and export behavior (D5).
   - [x] Explicit standard/contextual ligature policy through style inheritance,
     shaping, recovery and DOCX (D10/book typography).
2. All referenced visible content.
   - [x] Endnote anchor/number/body, its 38 text characters, canonical navigation,
     editing/layout and strict note-part export/reimport (D8, SDK 0.32). SDK 0.33
     completes the original target route with its header and both images present;
     the earlier header-stripped diagnostic is no longer the acceptance input.
   - [x] Default header model/import/layout: two paragraphs, 82 text characters
     and two embedded pictures (one PNG-named resource actually contains JPEG).
     SDK 0.33 owns the repeating story, image atoms/pixels and part-local resources;
     synthetic recovery/layout/strict two-cycle, real host and two-window native
     contracts pass. Complete original/edited acceptance is recorded below.
3. Complete document gate.
   - [x] Strict Open without unsupported/loss approval, with all text/list labels/
     links/note/header/images present and editable in the correct context.
     The untouched original, independent native fixtures and real host ribbon/
     selection workflow are qualified (SDK 0.33 / writer 0.15).
   - [x] Save As and two reopen cycles retain canonical content, targets, note/
     header/media, formatting, recovery and stable layout; original hash unchanged.
     Both the original and an atomically edited copy retain identical geometry and
     independent Poppler pixels across two cycles; both remain two pages, no issues.
   - [ ] Qualified Word/PDF comparison for this actual input. No adjacent PDF is
     currently supplied, so visual equivalence is not inferred from roundtrip.

Completing hyperlinks alone does not close this document gate. Avoid turning
unknown content into silent omissions or presenting a lossy copy as the original.
General limitations remain in D3-D14; this target does not require full support for
every unrelated Word object before these concrete features can be qualified.

<a id="docx-d3-inline-fields"></a>

### D3 Inline fields

Blocked by layout: `layout_document` rejects documents with fields. Needs the
two-pass field evaluation the model already specifies (`evaluate_field`, page and
page-count context), inline field text in layout, caret/selection rules and update
policy. Then DOCX: `fldSimple` and complex `fldChar` fields for PAGE, NUMPAGES, REF
and PAGEREF; other field codes (TOC, DATE, MERGEFIELD) are preserved as cached text
and reported until their semantics exist.

- [ ] Layout and editing of fields; [ ] DOCX mapping; [ ] Word comparison of page
  numbers and cross references.


<a id="docx-d4-hyperlinks"></a>

### D4 Hyperlinks

Model: semantic hyperlink ranges with an external target or a bookmark, plus tooltip
(open item in roadmap 4.2). Layout renders them as formatted text; the host activates
them and decides on any URL launch policy (the engine never fetches). DOCX:
`w:hyperlink` with `r:id` relationships and `w:anchor`; external targets stay strings.

- [x] Model and history; [x] layout/hit test; [x] host activation and editing;
  [x] DOCX mapping; [x] recovery payload extension.

Initial profile delivered 2026-12-09: paragraph-owned scalar-byte spans independent
of appearance; typing/deletion/case/split/join/Undo; external relationships and
internal anchors; tooltip, strict save/reopen and conditional recovery v24.
Ctrl+K edits one paragraph range or the current link; Ctrl+click and link context
actions use host-owned navigation. Generic context callbacks are replaceable for
embedding. Native selections enclose whole graphemes without changing imported
scalar-aligned metadata. See ADR 100 and QUALITY for evidence.

- [ ] General multi-paragraph creation, rich clipboard and PDF link annotations.
- [ ] Full Word hyperlink/navigation-frame/docLocation compatibility beyond the
  declared profile. Missing/wrong/duplicate relationships reject; nested links and
  unsupported navigation metadata remain explicit reports.


<a id="docx-d5-lists-and-numbering"></a>

### D5 Lists and numbering (simple lists first)

Model: numbering definitions (levels, formats, start, restart), a paragraph numbering
property and style-linked numbering; layout generates labels with hanging indents;
editing commands (toggle, promote/demote, restart/continue). DOCX: `numbering.xml`,
`numPr`, style-linked numbering, bullet fonts.

The user-selected sequence is **simple lists first, chapter numbering later**.
The current slice uses the actual decimal/bullet level-zero evaluation paragraphs;
unused Word hybrid-gallery levels do not become applied chapter semantics.

1. Simple lists (initial profile delivered 2026-12-09).
   - [x] Model/history and conditional recovery v25: independent counter IDs,
     positive start/pattern, paragraph membership, split/join and Undo.
   - [x] Generated marker shaping/screen/PDF without extra text bytes/carets;
     wrapped lines, pages and cell lists retain source-order counter values.
   - [x] Native ribbon/menu toggle, remove, restart/continue; Enter continues,
     empty-item Enter exits and Backspace at start unbinds.
   - [x] Strict numPr/numbering.xml roundtrip and actual twelve-paragraph target
     check, with explicit loss for unsupported numbering semantics.
2. Chapter/advanced numbering (later).
   - [ ] Multiple used levels, chapter/heading style links, restart dependencies,
     roman/alphabetic/legal formats and promote/demote commands.
   - [ ] List-aware rich/plain clipboard and user-selected custom start values.
   - [ ] Arbitrary label fonts/alignment/suffixes, RTL lists and advanced tab/label
     geometry, including large counters without hanging-space overflow.
   - [ ] Qualified live Word comparison for declared simple and chapter profiles.

See ADR 101 and QUALITY for architecture and actual evidence.


<a id="docx-d6-sections-headers-footers-and-page-numbering"></a>

### D6 Sections, headers, footers and page numbering

- [ ] Page text columns (`multiple-columns`): canonical column count/widths,
  gutters/separators, text flow, balancing and explicit column breaks; map
  section DOCX properties and compare actual line/page outcomes against Word.
  These are page columns, independent of table columns. The supplied two-column
  input remains strictly unsupported; a readable report is not implementation.

The initial default-header profile is independent of page fields (D3). Model:
sections (page setup, break type, columns later), header/footer
stories per section (default, first, even/odd) and page-number restart. Layout draws
them per page with field values; DOCX: `sectPr`, `headerReference`/`footerReference`,
`titlePg`, `evenAndOddHeaders`.

1. One default repeating header (SDK 0.33 / writer 0.15).
   - [x] Independent owned header story/distance, text editing/formatting/history,
     body separation and conditional recovery v31.
   - [x] Repeated physical paragraphs/pictures; automatic body start below header,
     including a reduced shared footnote budget and header continuation checks.
   - [x] Native pointer/keyboard/zoom, local Ctrl+A, two shared windows and real
     host ribbon/edit/Save As/reopen integration.
   - [x] Strict headerReference/part-local links/media and centered/right tab policy.
2. Full section/header/footer profile.
   - [ ] Multiple sections, first/even/odd header/footer variants and inheritance.
   - [ ] Footer stories, header tables, page fields/restarts and insertion UI.
   - [ ] Qualified live Word comparison for the declared profiles.


<a id="docx-d7-images-and-floating-objects"></a>

### D7 Images and floating objects

Inline images need inline layout and input; anchored objects follow
[floating-unit chapter](#floating-floating-units-shared-foundation-and-delivery-plan) (physical placement, text
exclusion, floating tables). DOCX: DrawingML pictures (inline and anchored), media
parts and relationships (embedded only), alternative text, text boxes
(`mc:AlternateContent` with a DrawingML choice).

- [x] Bounded inline PNG/JPEG picture profile: owned source atoms, immutable pixels,
  physical line geometry, deletion/Undo, shared view invalidation, raster/PDF,
  metadata, strict embedded DrawingML and part-local resources. Initial JPEG pixels
  export losslessly as PNG; conditional v31 retains ownership/metadata.
- [x] Header/body pictures, identity-equivalent transform normalization and explicit
  malformed/missing/external resource rejection; independently generated OPC tests.
- [ ] Arbitrary image formats/effects/crops/rotations, image insertion/property UI
  and rich image copy/paste; unsupported profiles remain explicit.
- [ ] Anchored picture layout; [ ] text boxes; [ ] floating tables through `tblpPr`.


<a id="docx-d8-footnotes-and-endnotes"></a>

### D8 Footnotes and endnotes

The model has distinct footnote/endnote stories and managed source-addressable
reference slots. Canonical Edit/history and TextEditor operate on owned note
paragraphs. Numbering, endnote flow and bounded footnote footer reservation are
implemented; actual note-part DOCX mapping and contextual return/navigation are
qualified. Note insertion/removal controls and broader note profiles remain open.
DOCX parts: `footnotes.xml`, `endnotes.xml`, separators and references.

1. Canonical prerequisites.
   - [x] Distinct appended endnote object/story roles, matching ownership validation,
     body reference maps, independent edits, deletion/Undo and conditional recovery
     v27. Existing footnote values and older payloads retain their meaning (SDK 0.27).
   - [x] Define atomic, source-addressable inline reference slots with before/after
     caret positions and deletion semantics; a collapsed attachment alone is not
     sufficient for normal Backspace/Delete, selection and copy behavior. SDK 0.28
     uses owned U+FFFC slots, tailored editing boundaries and conditional recovery
     v28. Plain UTF-8 copy retains the character only; rich note cloning stays open.
   - [x] Canonical effective numbering/start/restart/placement, source-order labels,
     independent counters and complete revision-bound page-context policy (SDK 0.29).
     Word defaults, effective DOCX globals/single-section overrides and recovery v29.
   - [x] New reference superscript/source formatting and prose typing isolation.
   - [x] Preserve resolved leading note-marker formatting and standard automatic
     separator/continuation templates needed by the actual document (SDK 0.32,
     conditional recovery v30). Derived numerals never become editable source.
   - [ ] Custom marks/separator stories, other formats and multi-section flow.
2. Shared geometry and editing.
   - [x] Managed LTR endnote reference glyphs with atomic source sides, wrapping,
     caret/hit/selection and appended paragraph-story flow across screen/PDF pages
     (SDK 0.30). Default initial/continuation separators; real note story IDs retained.
   - [x] Independent note paragraph editing, local Ctrl+A/Home/End/vertical motion,
     pointer boundary guards and shared-window history (writer 0.12).
   - [x] Managed footnote page-bottom/beneath-text reservation and original-paragraph
     continuation (SDK 0.31); feasible short notes follow references, long notes
     remain ordered. Keep chains and repeated-header table reservations include
     footer costs. Reference-bearing bands stay intact; oversized bands reject.
   - [ ] Reference-bearing row continuation, page-dependent numbering, complete
     bidi/hidden/legacy note admission, explicit footnote page breaks, custom
     body-marker/separator profiles and note tables. Default separators do not
     imply those profiles; impossible co-located starts may defer later notes.
   - [x] Contextual Go to note / Return to note reference using canonical positions.
   - [ ] Insertion/removal controls and complete navigation UI.
   - [ ] Rich note copy/paste preserving owned bodies, appearance and references.
3. File and acceptance qualification.
   - [x] Resolve note parts/relationships, note IDs and own-marker runs without
     flattening body text; malformed/missing/duplicate references reject.
   - [x] Strict managed paragraph-note export/reimport, v30 recovery and independent
     OPC/XML two-cycle qualification, with existing shared layout/PDF/native probes.
   - [ ] New live Word note comparison and the broader custom note profiles. Strict
     unsupported-file/layout gates remain active outside the admitted profile.


<a id="docx-d9-the-remaining-style-system"></a>

### D9 The remaining style system

Named character styles and linked styles in the model, table styles with conditional
formatting (`tblStylePr`), latent styles. Afterwards flattening (D2) is replaced by
real style round trips.


<a id="docx-d10-remaining-paragraph-and-character-features"></a>

### D10 Remaining paragraph and character features

Centered/right tab stops are now canonical through inheritance, layout, DOCX and
v31 recovery (SDK 0.33), including unused header-style stops. Decimal/bar tabs and
leaders remain open. Paragraph borders and shading, frames, drop caps, line
numbering, East Asian and complex-script properties (`bCs`, `szCs`, bidi), language
metadata. Each lands with model, layout, PDF and DOCX together.


<a id="docx-d11-review-comments-and-tracked-changes"></a>

### D11 Review: comments and tracked changes

Needs the review model of roadmap 6.2 (author, time, accept/reject, history
attribution). DOCX: `w:ins`, `w:del`, `rPrChange`/`pPrChange`, `comments.xml` with
replies. Not a visual-only feature: history semantics must be designed first.


<a id="docx-d12-preserving-what-is-not-understood"></a>

### D12 Preserving what is not understood

Policy and mechanism for opaque parts (custom XML, charts, SmartArt, embedded
objects, VBA is refused): keep the relationship graph and re-emit untouched parts, or
declare a lossy save. This decides whether "open, edit, save" can avoid destroying
content the engine cannot represent. Until then the omission dialog is the contract.


<a id="docx-d13-qualification-at-scale"></a>

### D13 Qualification at scale

Stratified corpus beyond 30 documents, optional Open XML SDK validation, Word
open/save without repair for every export, Word-rendered PDF comparisons measured
separately from structure, long-document and memory bounds, continued mutation and
sanitizer runs, non-Windows platforms. A compatibility report lists per-feature
status; it never reduces to one number.


<a id="docx-d14-host-polish"></a>

### D14 Host polish

Recent files, drag-and-drop and command-line open, save-a-copy, document properties
(`core.xml`), refusal messages for password-protected or macro files, a read-only
compatibility banner, remembering the DOCX path across sessions, and DOCX-specific
autosave behavior next to the SQLite recovery store.


<a id="docx-verification"></a>

### Verification

Engine: `turjan-document-contracts` (replacement, atomicity, ID frontier).
Typelior: `tests/docx` (roundtrip including open into a live document, independent
ZIP/XML checks, hostile packages, normalizations, damaged-XML mutations, pinned
fixtures, optional Word capture), `typelior-docx-workflow-model` (open/undo, recovery
codec, omissions, atomic save, failures), and the native application smoke
(real files, shared views and layout, undo/redo of Open). Windows is the qualified
platform; other platforms, network paths, fsync durability and very large files are
not.


<a id="docx-risks-and-open-decisions"></a>

### Risks and open decisions

- Freezing autofit and flattening character styles trade future editing behavior for
  openable files; the information notice must stay visible until D9 and a real autofit
  model exist.
- Importing a field, list or object before its layout exists would produce a document
  the engine cannot display; keep the report-and-refuse behavior until each model and
  layout step lands.
- Word-specific behavior (compatibility mode, rounding) is only known where an owned
  Word capture exists; extend captures per step instead of assuming.
- Saving a document that contains features the exporter drops is possible only with an
  explicit omission approval; a lossless "preserve" mode (D12) is a separate design.

<a id="history"></a>

## Development history and phase evidence

The records below retain their original dated claims and qualification scopes.
They preserve architecture decisions, delivered milestones and measurements;
the current execution order and detailed chapters above determine active work.
No code or acceptance result changed merely because these records moved here.


<a id="shared-milestone-record"></a>

### Milestone record

| Date | Milestone | Evidence and scope |
| --- | --- | --- |
| 2026-11-28 | Phase 1 foundation complete | Core/view API, headless build and installed-consumer checks; diagnostic views only |
| 2026-11-28 | Phase 2 model/research gates complete | [Results and test matrix](#stage2-phase-2-results-and-phase-3-entry-gate); production structure/layout and writer DOCX roundtrip remain open |
| 2026-11-28 | Phase 3.1 canonical topology delivered | Snapshot-owned stories/tables/frames/notes, atomic deletion/undo and story-aware REF; source/installed qualification passes |
| 2026-11-28 | Phase 3.1 basic headless flow delivered | Installed layout 5/5, actual four-page bitmap/PDF proof, caret/fallback/bidi/conformance tests; exact profile limits in docs/LAYOUT.md |
| 2026-11-28 | Workspace relocation verified | [New paths and per-project results](../../fltk-writer/docs/RELOCATION.md); shared SDK roots unchanged |
| 2026-11-28 | Phase 3.2 native body viewport delivered | [Architecture/API](../../fltk-writer/docs/VIEWPORT.md), installed native/screen-PDF 2/2, canonical output/layout 5/5 and source/installed app 5/5 each; input/recovery remains 4.1 |
| 2026-11-29 | Phase 4.1 initial editing/recovery and Typelior shell | [Editing contract](../../fltk-writer/docs/EDITING.md), shared native windows and [SQLite recovery](RECOVERY.md); platform qualification remains open |
| 2026-11-29 | Independent Turjan++ engine extracted | [ADR-033](../../fltk-writer/docs/adr/033-independent-engine.md); minimal/full/isolated engine builds, independent widgets and source/installed app 9/9; byte-identical pre-extraction checkpoint |
| 2026-11-29 | Typing flicker and excessive repaint fixed | [ADR-034](../../fltk-writer/docs/adr/034-incremental-repaint.md); retained pending pages, dirty glyph regions/tiles and local caret damage; native partial/full pixel comparison |
| 2026-11-29 | Themed filled selection and selected-paragraph alignment | Actual light/dark/pale selection pixel checks; left/center/right/justify across selected paragraphs, boundary/reversal/atomic undo and centered layout verified in source/installed app smoke |
| 2026-11-29 | Neutral light/dark scrollbars and logical word navigation | Native theme captures inspected; Ctrl word movement/selection qualified with installed headless 3/3, native 4/4 and source/installed Typelior 9/9 each; dictionary/visual navigation remains open |
| 2026-11-29 | First editable rectangular tables delivered | [ADR-035](../../fltk-writer/docs/adr/035-editable-tables.md); headless 5/5, layout/PDF 7/7, native 4/4, source/installed app 11/11 each; v1 recovery unchanged. Inline images and rich tables remain open |
| 2026-11-29 | Image resource foundation delivered | [ADR-036](../../fltk-writer/docs/adr/036-owned-image-resources.md); owned RGBA8, shared immutable snapshots/history, deep import and conditional v2 recovery. Inline layout, paint and native input remain open |
| 2026-11-29 | Reusable native ribbon introduced | fltk-ribbon source/installed 1/1 each; Typelior source/installed 12/12 each; Home/Insert/View/Table tools, context, collapse/focus, light/dark and narrow overflow verified |
| 2026-11-30 | Table row/column insertion | [ADR-037](../../fltk-writer/docs/adr/037-table-row-column-insertion.md); four ribbon/menu commands, stable existing IDs, exact undo and grown-table recovery; model 6/6, layout/PDF 7/7, native 4/4, app source/installed 12/12 each |
| 2026-11-30 | Nested tables delivered | [ADR-038](../../fltk-writer/docs/adr/038-nested-cell-tables.md); inner-owner commands, parent caret/Tab exits, recursive whole-row layout, deepest hits and independent nested PDF proof; model 6/6, layout 7/7, native 4/4, app source/installed 12/12 each |
| 2026-11-30 | Functional Home paragraph controls | [ADR-040](../../fltk-writer/docs/adr/040-home-paragraph-controls.md); three families/twelve faces, editable size, six presets/gallery, mixed values and paragraph dialog; character runs and linked styles remain open |
| 2026-11-29 | Atomic word deletion delivered | Ctrl+Backspace/Delete, exact range/caret/reference undo, conservative paragraph joins and no-op barriers; headless 4/4, native 4/4, source/installed app 10/10 each. First tables/inline images are the next larger priority |


<a id="shared-application-test-ownership"></a>

### Application test ownership

Typelior is the standalone word processor and integration/reference host. The
engine and FLTK widgets stay in this repository as independent targets; headless
unit contracts and minimal component/package checks remain here. The Word corpus
and end-to-end scenarios live in Typelior. Word parity or better is its qualification
target, measured separately for compatibility, typography, editing and performance.
Phase 2 evidence is consolidated in [Typelior's results](#stage2-phase-2-results-and-phase-3-entry-gate).
Production core dependencies are C++20 and utf8proc 2.12; optional views use FLTK.
The optional shaping component now links HarfBuzz; core/view-only
targets do not. The optional renderer/paged-view targets use the qualified FreeType/Cairo adapter. Field contexts and explicit PDF pages are synthetic;
basic headless pagination and structure edits are implemented; rich layout/editor
interaction remain later work.

Current phase 3 evidence: [Typelior progress](#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered).
The initial 3.1 body-text profile and 3.2 native painting/scroll/zoom are delivered;
4.1 input/editing/recovery is in progress; its remaining qualification is listed above. The profile/advanced-feature limits are explicit in docs/LAYOUT.md.


<a id="shared-native-ribbon-delivery-2026-11-29"></a>

### Native ribbon delivery (2026-11-29)

- [x] Build independent fltk-ribbon Group/Page/Ribbon with FLTK-only dependencies,
  native keyboard/mnemonics, tab overflow, scrollable groups and contextual ownership.
- [x] Qualify native construction/destruction, callbacks, focus, resize/collapse and
  independently installed consumption (1/1 source and installed contracts each).
- [x] Introduce Home/Insert/View/Table tools in Typelior, sharing existing commands,
  active-view state, translation and light/dark themes; inspect narrow overflow.
- [ ] Add remaining table row/column deletion, structural selection and table properties.
- [ ] Add key-tip overlays, full accessibility qualification, style/font galleries
  and the additional controls as their actual engine commands become available.

Nested table insertion/layout is now implemented within the documented 16-level,
whole-outer-row profile. It reuses existing canonical topology; richer table behavior
and Word fidelity qualification remain open.
See [component API](../../fltk-ribbon/API.md) and
[application evidence](#stage4-phase-41-progress---initial-editor-and-typelior-application).


<a id="shared-table-operations-delivered-2026-11-30"></a>

### Table operations delivered (2026-11-30)

- [x] Insert rows above/below and columns left/right through canonical commands,
  native Table tools/menu, stable existing IDs and atomic caret/selection undo.
- [x] Qualify late-caret maps, read-only/cross-window commands, canonical width
  recomputation, partial/full grid paint, ribbon callbacks and grown-table recovery.
- [ ] Delete rows/columns with complete nested ownership/history restoration.
- [x] Nested interactive table insertion and recursive cell layout/hit-testing,
  bounded to 16 levels with whole outer-row pagination and independent output proof.
- [ ] Custom column widths, merged cells, repeated headers and split-row pagination.

The first primitive/editor insert operations cap resulting dimensions at 64 each;
actual layout still enforces available page width and whole-row height. Existing
format fields/SQLite compatibility remain unchanged. [ADR-037](../../fltk-writer/docs/adr/037-table-row-column-insertion.md).


<a id="shared-nested-table-delivery-2026-11-30"></a>

### Nested table delivery (2026-11-30)

- [x] Insert tables inside cells with parent-caret undo, inner-owner commands and
  first/last-cell Tab exits into the parent story.
- [x] Recursively measure nested content width/height, grow and paginate whole outer
  rows, and resolve hits to the deepest canonical cell (maximum 16 table levels).
- [x] Verify actual nested app editing/history, partial/full native paint, isolated
  recovery and independent nested PDF/raster text/cell geometry.
- [ ] Split oversized outer rows, support merged/custom-width cells and rich
  selections across nested tables; qualify Word compatibility on a declared corpus.

No new persisted fields or dependencies. [ADR-038](../../fltk-writer/docs/adr/038-nested-cell-tables.md).


<a id="shared-insertion-and-formatting-interface-direction-2026-11-30"></a>

### Insertion and formatting interface direction (2026-11-30)

The owner's Insert/Table Design/Table Layout references define broader command and
property scope. The [capability map](INTERFACE-CAPABILITIES.md)
records actual model support, reusable controls and four next work packages.

- [ ] Add a reusable table dimension-grid popup and coherent SVG command assets;
  commit once, cancel without edits and qualify keyboard/theme behavior.
- [x] Add canonical mixed character runs, selected-range formatting and typing
  attributes, then font/size controls with effective/mixed selection state (ADR-042).
- [ ] Add structural table selection/deletion and authored size/margin/alignment/
  border/shading/span/style properties with canonical output and history.
- [ ] Expand insertion to images, links/fields, sections/header/footer/text boxes
  and review through qualified model/layout/command/UI slices.

Unchecked entries remain planned. Fine Word-like ribbon painting follows functional
interaction; a button/gallery is not evidence that its authored model exists.


<a id="shared-future-specialized-object-editors-2026-11-30"></a>

### Future specialized object editors (2026-11-30)

Optional independent programs/components may edit future typed objects, activated
by explicit double-click/Edit object. Retain owned native data and a renderable
representation so display/PDF do not require an installed provider. An external
window and a compatible component subwindow use the same canonical command/history
boundary. This remains outside the core diagram/chart-authoring scope.

- [ ] Select one actual open-source provider and qualify its exchange/component
  contract before adding generic plugin infrastructure.
- [ ] Define typed native payload and render-representation ownership/encoding,
  activation adapters, cancellation/conflict handling and atomic result application.
- [ ] Verify undo/recovery, absent providers, concurrent text edits and deleted/
  replaced object targets with synthetic data.

[ADR-039](../../fltk-writer/docs/adr/039-hosted-object-editors.md) records the future direction and
limits. No hosted editor or Word/OLE interoperability is implemented yet; ordinary
image insertion, formatting and document usability retain priority.


<a id="shared-functional-home-ribbon-delivered-2026-11-30"></a>

### Functional Home ribbon delivered (2026-11-30)

- [x] Add actual Serif/Sans/Mono family choice with twelve pinned bundled font faces
  and editable/menu point sizes (including decimal input) over persisted properties.
- [x] Add six copied paragraph-style presets and a small gallery, selected-paragraph
  B/I/alignment, indent commands and a native before/after/indent dialog.
- [x] Resolve common/mixed property state, preserve pending input while polling,
  refresh translated captions/tooltips and verify actual callbacks/Cancel/Apply/undo.
- [x] Check real styled RGB/PDF output and embedded faces from all three families.
- [x] Add character runs/word-only formatting and view-local typing attributes
  (ADR-042 below).
- [x] Add managed paragraph definitions/inheritance and next-style on Enter (ADR-043).
- [x] Add initial underline/color/highlight (ADR-051).
- [ ] Add named character/list styles.
- [x] Add installed font discovery/browsing and pinned font icons (ADR-045/048/051).
- [ ] Extend coverage and galleries toward the full declared profile.

This is a usable whole-paragraph Home slice, not completion of the mixed-run model.
Existing stored fields/version are unchanged. [ADR-040](../../fltk-writer/docs/adr/040-home-paragraph-controls.md).


<a id="shared-reusable-ribbon-foundation-delivered-2026-11-30"></a>

### Reusable ribbon foundation delivered (2026-11-30)

- [x] Replace manual Home group placement with measured large/small columns,
  a native split action/menu, gallery and settings launcher.
- [x] Add priority-based compact groups with the same native controls in bounded
  panels; restore values, owner and focus through Close/Escape and expansion.
- [x] Add fourteen pinned MIT SVG command assets, local hashes/license/notice and
  reused DPI-aware toolbar/CSS hover/checked/active rendering.
- [x] Qualify ribbon source/installed contracts (1/1 each), actual app compact-panel
  command/undo and source/installed Typelior suites (13/13 each), plus visual/PDF QA.
- [ ] Add modeless outside-click panel dismissal, key tips, richer gallery previews
  and broader accessibility/DPI/platform qualification.
- [x] Add installed-font selection (ADR-045/048); character runs are in ADR-042.
- [ ] Add authored table column widths/resizing; UI composition alone does not
  implement those document operations.

[ADR-041](../../fltk-writer/docs/adr/041-ribbon-foundation-adoption.md) links application integration
to the reusable component's decisions. fltk-cell is not a ribbon layout dependency;
its actual data-table rendering/editing role was inspected and recorded.


<a id="shared-style-preview-gallery-delivered-2026-11-30"></a>

### Style preview gallery delivered (2026-11-30)

- [x] Replace ordinary style-button painting with flat formatted samples/captions,
  themed hover/selection frames and a fixed paging/expand column.
- [x] Replace the separate style dropdown with the same six presets in a bounded
  grid, with native keyboard focus, Enter/Space and outside/Escape cancellation.
- [x] Reuse actual item/command state, preserve host dispatch/ownership, and qualify
  grid use inside compact panels plus canonical Quote application/undo.
- [x] Add managed paragraph definitions/editing and linked usages through the manager.
- [ ] Add custom gallery membership and document hover preview; samples remain
  illustrative native typography.

[fltk-ribbon ADR-003](../../fltk-ribbon/docs/adr/003-preview-gallery.md) records reuse,
API 0.2 migration and scope. No engine/schema/payload fields change.


<a id="shared-ribbon-spacing-and-next-formatting-scope-2026-11-30"></a>

### Ribbon spacing and next formatting scope (2026-11-30)

- [x] Remove unused bottom ribbon space: fit 150 logical pixels, reserving native
  scrollbar height only for actual horizontal overflow; retain captions/collapse.
- [x] Deliver canonical character runs/selected-letter and word formatting, typing
  attributes, mixed-property UI, edit/history/recovery and shaped RGB/PDF (ADR-042).

Paragraph alignment/indents remain paragraph properties; family/size/B/I now have
true character scope. Current presets are copied values, not linked definitions.


<a id="shared-selected-characters-and-typing-delivered-2026-11-30"></a>

### Selected characters and typing delivered (2026-11-30)

- [x] Store sparse resolved family/size/B/I spans over paragraph defaults, with
  immutable snapshots, atomic commands/history and insert/erase/split/join maps.
- [x] Make font/size/B/I target selected letters/words; a caret chooses view-local
  typing style. Keep paragraph alignment/indents/preset scope separate.
- [x] Resolve mixed values, preserve independent windows and native undo behavior,
  and reset direct spans when applying a paragraph preset.
- [x] Shape and paint actual mixed faces/sizes in body/cells, retain hits/selection
  and partial repaint, and verify production PDF/fonts/Unicode independently.
- [x] Preserve legacy v1/v2 reads and exact frozen v1 bytes; encode v3 for new spans
  inside the same SQLite schema, including any owned image resources.
- [x] Add system-font browsing, initial underline/color/highlight and linked
  paragraph definitions (ADR-043/045/048/051).
- [ ] Add paragraph-mark formatting, joining-script context and advanced typing geometry.

[ADR-042](../../fltk-writer/docs/adr/042-selected-character-formatting.md) records the resolved-span
model, reuse, static SDK 0.2 rebuild and persistence boundary. Old readers do not
support v3. Phase 4.1 still has platform input/navigation work; DOCX, image layout,
rich tables, review and Scheme/AI remain open. No Word/performance parity is claimed.

Qualification for selected-character delivery: source/installed Typelior **14/14
each**, headless model **8/8**, layout/independent PDF **9/9**, native viewport/
input/repaint **4/4**, engine core/full and installed core contracts **1/1 each**.
Actual Home embedded-font/Unicode PDF and selected-word/light/dark visual proofs
pass on Windows/MSVC Release. See
[progress and limits](#stage4-selected-wordletter-formatting-and-typing-attributes-2026-11-30).


<a id="shared-managed-paragraph-styles-delivered-2026-11-30"></a>

### Managed paragraph styles delivered (2026-11-30)

- [x] Add document-owned stable ID/key/name definitions with optional font/layout
  properties and validated base/next references; reject cycles and missing targets.
- [x] Propagate inherited edits to descendants and linked non-direct paragraph
  groups, preserving direct text spans, explicit boundaries, snapshots and history.
- [x] Follow next style on Enter, retain links on splits/new cells and detach usages
  preserving appearance when an unreferenced definition is removed.
- [x] Add native manager create/rename/edit/delete/save/apply, inherited choices and
  private illustrative preview. Keep default ribbon identity stable across rename.
- [x] Persist definitions/links through conditional v4; retain old payload reads and
  exact v1-v3 writer behavior without definitions. Rebuild static SDK 0.3 consumers.
- [ ] Add named character/list styles and full per-property direct precedence;
  custom gallery membership, templates/defaults and shortcuts follow.
- [ ] Add the remaining real engine properties from the owner's examples:
  decorations/color/language/proofing, line/keep/widow rules, advanced tabs/leaders,
  paragraph borders/shading and semantic list definitions. Frame flow is separate.

[ADR-043](../../fltk-writer/docs/adr/043-managed-paragraph-styles.md) and the
[style capability map](STYLE-CAPABILITIES.md) document boundaries.
This initial paragraph manager does not complete Word style semantics or phase 4.1.

Managed style qualification passes on Windows/MSVC Release: source/installed app
15/15 each, model 9/9, layout/PDF 9/9, native 4/4, engine core/full and installed
core consumer 1/1 each. Actual manager light/dark and production PDF checks pass.
[Progress and limits](#stage4-managed-paragraph-styles-2026-11-30).


<a id="shared-style-format-menu-and-inherited-checkboxes-delivered-2026-12-01"></a>

### Style Format menu and inherited checkboxes delivered (2026-12-01)

- [x] Compact the main manager around identity/base/next, summaries and a larger
  illustrative paper preview; place Format at bottom-left.
- [x] Add real Font, Paragraph and Tabs child dialogs over the private style draft,
  with nested OK/Cancel and no publication until main Save/Apply.
- [x] Replace boolean dropdowns with native three-state checkboxes: on/off/gray
  inherit, including keyboard/mouse handling and translated tooltip/legend.
- [x] Package the generic checkbox as an installed standalone fltk-css header and
  qualify source/installed app workflows, component input and installed consumer.
- [x] Use list/Set/Delete/Clear all for left tab stops and preserve inherited versus
  explicitly empty values.
- [ ] Implement the remaining font/paragraph properties, borders/shading, language,
  frames, numbering and shortcut windows with actual engine/host semantics first.

[ADR-044](../../fltk-writer/docs/adr/044-style-format-subdialogs.md). Existing engine SDK 0.3 and
payload v4 remain unchanged. Windows: app source/installed 15/15 each, CSS native
3/3 and installed header consumer 1/1; actual light/dark and production PDF checks.


<a id="shared-installed-fonts-and-canonical-style-preview-delivered-2026-12-01"></a>

### Installed fonts and canonical style preview delivered (2026-12-01)

- [x] Offer installed Windows font families in Home and style editors, load exact
  real faces lazily and retain collection/variable-instance coordinates.
- [x] Refresh engine resources without replacing document/views/history; publish
  background results only for the current snapshot and resource generation.
- [x] Add direct Modify-style formatting controls, resolved description and real
  apply choice; use canonical contextual and Font-child previews.
- [x] Qualify four actual OS font variants, variable output and independent PDF
  embedding/Unicode/point-size/raster agreement through Typelior-owned tests.
- [x] Add initial underline/color/strike/script properties (ADR-051).
- [ ] Add remaining effects, rich paragraph rules, named character styles and
  remaining style/template/gallery semantics.

[ADR-045](../../fltk-writer/docs/adr/045-system-fonts-and-style-preview.md),
[font architecture](FONTS.md) and
[current progress](#stage4-phase-41-progress---initial-editor-and-typelior-application) record the exact SDK 0.3.1,
Windows coverage and limitations. Source/installed app 17/17 each, model 9/9,
layout/PDF 9/9, native 4/4 and core/full/installed core 1/1 each pass. Phase 4.1
remains in progress; the font effects in the reference are not implemented yet.


<a id="shared-missing-bolditalic-variants-corrected-2026-12-01"></a>

### Missing bold/italic variants corrected (2026-12-01)

- [x] Prefer real styles, synthesize missing B/I explicitly and let Century format.
- [x] Share canonical shaping/bounds/RGB/PDF and retain searchable embedded text.
- [x] Fix reversed synthetic-italic PDF slant and independently check the matrix,
  point sizes, actual Home callbacks and strict fallback raster agreement.

SDK 0.3.2 adds resource flags only; no file/SQLite/payload changes.
[ADR-046](../../fltk-writer/docs/adr/046-missing-font-style-synthesis.md) supersedes the prior strict
real-face policy. Word-version-specific synthetic metrics remain unqualified.


<a id="shared-anathrion-extension-contract-and-reusable-font-chooser-2026-12-01"></a>

### Anathrion extension contract and reusable font chooser (2026-12-01)

- [x] Record Anathrion as a first-class embedding host: clinical semantics/actions/
  storage stay outside the editor, with no Typelior chrome or recovery dependency.
- [x] Specify default/augment/fully replace/suppress context-menu policy, mouse and
  keyboard context, stale-revision/read-only rules and scoped lifetime requirements.
- [x] Specify custom marker painting, hit/hover/tooltips/cursors, clicks/drags/
  capture/cancellation, zoom/DPI/current-layout mapping and targeted invalidation.
- [ ] Implement scoped widget hooks and the two-view/two-host integration fixture
  before claiming Anathrion marker/menu support. Persistent/exportable annotations
  need explicit model/storage semantics; view overlays must not become PDF content.
- [x] Build standalone fltk-fontchooser and adopt it in Home/Modify style/Font,
  with editable filtering, per-face previews, shared session MRU and cancellation.
- [x] Keep chooser FLTK-only; let Typelior supply canonical bounded row previews
  without advancing the document's font generation or relaying out its content.

[Host contract](../../fltk-writer/docs/HOST-EXTENSIONS.md),
[ADR-047](../../fltk-writer/docs/adr/047-host-menus-and-interactive-markers.md) and
[ADR-048](../../fltk-writer/docs/adr/048-font-chooser-host-adoption.md) distinguish accepted future
extension work from implemented chooser behavior. Engine SDK 0.3.2 and all stored
formats remain unchanged. Theme-font grouping, accessibility and platform coverage
remain later qualification; no full Word font-menu parity is claimed.


<a id="shared-theme-consistent-picker-and-ribbon-feedback-2026-12-01"></a>

### Theme-consistent picker and ribbon feedback (2026-12-01)

- [x] Restore the font arrow through native FLTK choice drawing and scheme colors.
- [x] Add arrow/list versus insertion/search cursors and independent theme-derived
  per-font hover, damaging only previous/new rows without a document command.
- [x] Reuse one DialogLauncher in Paragraph/Styles and shrink section captions by
  about 20%, preserving command text sizes and geometry.
- [x] Verify source/installed components, both app suites and light/dark output.

[ADR-049](../../fltk-writer/docs/adr/049-theme-feedback-and-dialog-launchers.md) records decisions and
Windows evidence: app 17/17 each; chooser 2/2 plus installed 1/1; ribbon 1/1 each.
This is phase 4.1 interface refinement, not completion of the remaining model,
styles or Anathrion host-extension work. Stored formats/engine SDK are unchanged.


<a id="shared-flat-native-chrome-and-functional-font-group-2026-12-01"></a>

### Flat native chrome and functional Font group (2026-12-01)

- [x] Optional flat native CSS scheme; compact content/group/expanded sizes
  64/88/130, smaller controls and aligned caption baselines.
- [x] Functional SVG B/I/U, underline style, strike, sub/super, colors/highlight,
  custom chooser/last-color swatches and shared Font settings.
- [x] Canonical properties, mixed/inherited/typing state, clear/case undo, exact
  decoration metrics, script geometry and common RGB/PDF/complete ink bounds.
- [x] Contrasted selection independent of authored ink/highlight.
- [x] Private Font dialogs for direct selection/styles and preview; explicit
  automatic/none versus keep-existing/inherit.
- [x] Bounded v5 appearance recovery, v1-v4 reads/exact legacy writes and unchanged
  SQLite schema; require consistently rebuilt engine 0.4 consumers.
- [ ] Complete advanced Word effects/menus, full Unicode/locale case, cross-color
  kerning/ligatures, font-specific scripts, shortcuts/accessibility. Full Word
  parity and the rest of phase 4.1 are not complete.

[ADR-050](../../fltk-writer/docs/adr/050-flat-native-font-chrome.md),
[ADR-051](../../fltk-writer/docs/adr/051-character-appearance-font-group.md) and
[capability detail](STYLE-CAPABILITIES.md) distinguish real controls
from remaining work. Anathrion extension hooks remain a separate open package.

- [x] Include paint-only properties/script shifts in raster invalidation; verify
  actual RGB changes/clear and exact partial/full redraw.
- [x] Correct fractional-DPI caret fringe without whole-widget refresh. Windows
  viewport tests 4/4, model 9/9, layout/PDF 9/9 and app source/installed 17/17 each.
  [Evidence and limitations](QUALITY.md).

- [x] Preserve internal bookmarks/fields/styles and old/late tracked ranges during
  simple case conversion, including inverse UTF-8 growth/shrink mapping and undo/redo.

- [ ] Isolate the earlier intermittent paragraph-selection UI smoke failure;
  subsequent focused/source/installed/ASAN runs pass, but its precise cause remains
  unproven. See [quality evidence](QUALITY.md).


<a id="shared-native-dropdown-consistency-2026-12-01"></a>

### Native dropdown consistency (2026-12-01)

- [x] Reuse native FLTK input/menu behavior with one compound field frame and
  matching font/size arrow geometry and press timing.
- [x] Let SplitButton adopt an actual styled native menu; share action/menu CSS
  and clear its transient press after native cancellation.
- [x] Give Aa separate text/arrow space and center group captions without a
  duplicate outside label. Existing 64/88/130 geometry remains.

See [ADR-052](../../fltk-writer/docs/adr/052-consistent-native-dropdown-composition.md). These changes
do not alter the engine SDK, authored document, checkpoint or SQLite format.


<a id="shared-color-palettes-and-font-hierarchy-2026-12-01"></a>

### Color palettes and Font hierarchy (2026-12-01)

- [x] Separate reusable FLTK colorchooser repo with visual text/highlight palettes,
  document-reference contrast and Standard/Custom byte-RGB/hex editing.
- [x] Put white at the free plane's top-left and black along its bottom, with
  edge snapping, hue slider and exact keyboard/numeric input.
- [x] Group native Font settings and center an exact natural-size sample; nested
  color choices remain private until parent OK.
- [x] Use 90% section captions aligned to the launcher's lower stroke.

No engine/checkpoint/SQLite format changes. Book tracking/scale/kerning authoring
remains the explicit next typography package above. See
[ADR-053](../../fltk-writer/docs/adr/053-color-palettes-font-dialog-and-book-typography.md).


<a id="shared-modal-dropdown-correction-2026-12-01"></a>

### Modal dropdown correction (2026-12-01)

- [x] Keep reusable font/color popups above an active modal using FLTK's native
  modal-menu mechanism; verify Windows owner/stacking after raising the parent.
- [x] Restore editable native font-size dropdowns in Modify style and Font/Style
  font, sharing Home's list while retaining empty/inherit and decimal-comma input.

This corrects phase 4.1 UI behavior; book-typography and the other open engine/input
requirements remain open. No authored document/checkpoint/SQLite format changes.
See [integration design](DEVELOPMENT.md#dropdowns-inside-modal-dialogs-2026-12-01).


<a id="shared-word-style-font-tab-and-effects-2026-12-01"></a>

### Word-style Font tab and effects (2026-12-01)

- [x] Expanded family/face/point lists, color/underline row, three-column effects,
  canonical preview and private reset/OK/Cancel; marker remains on the ribbon.
- [x] 18 underline modes and own color; shadow/outline/opposing relief, synthetic
  small capitals, simple display capitals and default hidden-text omission.
- [x] Canonical inherited/mixed/typing/history, conditional v6 recovery with old
  readers/encodings retained, and synthetic glyph/PDF/RGB/native validation.
- [ ] Font-designed small caps, richer hidden visibility/structure, locale casing,
  advanced OpenType and Word-equivalent typography/paint remain later work.

See [ADR-054](../../fltk-writer/docs/adr/054-word-font-tab-and-canonical-effects.md). Phase 4.1 remains
in progress and the separate book-spacing package remains open.


<a id="shared-style-navigation-and-screen-text-2026-12-02"></a>

### Style navigation and screen text (2026-12-02)

- [x] Reuse fltk-dock for the Styles launcher's dockable/floating pane and native rows.
- [x] Share stable-key context/dropdown actions, actual-name previews, gallery
  membership, custom-style edits and Undo; retain inherit/on/off semantics.
- [x] Keep preview resources private and bounded to visible rows.
- [x] Enable raster-only light hinting, automatic black ink and Windows ClearType
  RGB/BGR sampling while retaining canonical glyph positions and vector PDF.
- [x] Compare complete character paint state for partial repaint invalidation.
- [ ] Persist pane/gallery preferences; implement character/linked styles and
  disjoint style-use selection when their canonical engine semantics exist.
- [ ] Continue book typography (tracking/scale/kerning/OpenType), remaining style
  subdialogs and Word reference qualification. Phase 4.1 remains in progress.

See [ADR-055](../../fltk-writer/docs/adr/055-style-pane-and-context-actions.md),
[ADR-056](../../fltk-writer/docs/adr/056-screen-font-sampling.md) and
[Typelior qualification](QUALITY.md). No checkpoint/SQLite schema
change or full Word-equivalence claim accompanies this UI/rendering increment.


<a id="shared-style-list-interaction-correction-and-window-placement-2026-12-02"></a>

### Style-list interaction correction and window placement (2026-12-02)

- [x] Reproduce idle scroll-origin drift and partial-damage loss before correcting.
- [x] Replace per-row widgets with Fl_Table plus fltk-cell name/image/menu cells.
- [x] Fix generic dock child-only damage without whole-document repaint.
- [x] Test native hits/menus/hover/wheel/drag cancel, resize/move/float/redock,
  themes and previews at 100/125/150/200 percent; constant widgets at 1000 styles.
- [x] Keep Escape from closing editing windows; retain dialog/menu cancellation.
- [x] Remember the main window rectangle/maximization per monitor/DPI profile via
  standalone fltk-utils, with isolated source/installed preference tests.

This corrects the phase 4.1 UI increment; remaining typography/style/Word targets
stay open. See [ADR-057](../../fltk-writer/docs/adr/057-style-table-and-window-utilities.md).


<a id="shared-next-ordered-package-book-character-typography-then-paragraph-2026-12-02"></a>

### Next ordered package: book character typography, then Paragraph (2026-12-02)

1. **Canonical character typography (delivered initial profile).**
   - [x] Add tracking, horizontal scale, explicit baseline position and kerning
     policy/size threshold to inherited, mixed and direct character formatting.
   - [x] Reuse HarfBuzz/FreeType/Cairo for common wrap/caret/selection/ink/PDF
     geometry. Keep UTF-8/IDs/history and unchanged-property rendering stable.
2. **Recovery and the Advanced Font page.**
   - [x] Preserve old checkpoint reads/exact old writes when new properties are
     absent, retaining SQLite and reversible character/style/typing edits.
   - [x] Compose native Advanced controls and exact preview for direct selection
     and style definitions, including inherit/keep, Reset and private Cancel/OK.
3. **Qualification and delivery.**
   - [x] Cover geometry, line breaks, Unicode clusters, inherited/mixed state,
     undo/recovery, native UI, PDF and Word reference observations where available.
   - [x] Update designs/API/ADRs and source/installed consumers; commit/push the
     completed increment. Record limitations rather than claiming Word parity.
4. **Paragraph formatting dialog (active; first slice delivered).**
   - [x] Share direct/style drafts, native grouping, alignment, side/special
     indents, before/after spacing, page-break and live preview.
   - [x] Reuse nested Tabs; preserve private child/parent Cancel, mixed state,
     explicit false/empty and one reversible paragraph command.
   - [x] Add canonical line-spacing mode/value: single, 1.5/double/multiple,
     at-least/exact; include inheritance, typing/split rules, recovery and PDF.
   - [x] Match the two-page reference structure: Indents and spacing / Text flow,
     centimeter indents, point spacing, native spinners and shared preview/Tabs.
   - [x] Add text-flow rules: keep-with-next, keep-lines and widow/orphan policy
     in pagination with working native controls and synthetic engine/PDF fixtures.
   - [x] Qualify seven initial pagination cases against captured Word output.
   - [ ] Qualify combined paragraph/table/page behavior, units/accessibility,
     Word parity and remaining tab alignments/leaders.
   - [ ] Add outline level/collapsed headings, mirrored indents and contextual
     same-style spacing with their navigation/page semantics. Keep line-number
     suppression and no-hyphenation tied to implemented numbering/hyphenation.
   - [ ] Add context-specific text-box wrapping and template defaults only when
     those engine/template workflows exist; do not imply document-level behavior.

Book typography uses Turjan SDK 0.6 and conditional host payload v7; SQLite schema
remains unchanged. The new Word typography reference capture is still pending
because Word was already open; the existing Word baseline remains qualified. See
[ADR-058](../../fltk-writer/docs/adr/058-book-character-typography.md) and
[actual verification](QUALITY.md).

The shared Paragraph first slice reuses existing canonical properties and keeps
SQLite/checkpoint format unchanged. See [ADR-059](../../fltk-writer/docs/adr/059-shared-paragraph-dialog.md).


<a id="shared-paragraph-line-spacing-and-architecture-cleanup-2026-12-02"></a>

### Paragraph line spacing and architecture cleanup (2026-12-02)

- [x] SDK 0.7 canonical rule/value, exact clipping and shared body/cell/page output.
- [x] Conditional host v8 recovery, with exact v1-v7 compatibility and unchanged SQLite schema.
- [x] fltk-utils OptionalNumber: native repeat controls, blank/zero, comma input and exact unedited values.
- [x] Dedicated Paragraph/Tabs module and shared concrete native dialog helpers.
- [x] Private Application ownership header; move UI/recovery fixture bodies under tests/.
- [x] Central current architecture overview with API/ownership/edit-flow links.
- [x] Implement actual keep-with-next, keep-lines and widow/orphan pagination, then expose their controls.
- [ ] Qualify full Word paragraph behavior and plan paragraph/pagination caches for large books.

See [ADR-060](../../fltk-writer/docs/adr/060-canonical-line-spacing.md),
[ADR-061](../../fltk-writer/docs/adr/061-native-optional-number.md),
[ADR-062](../../fltk-writer/docs/adr/062-application-and-fixture-source-boundaries.md) and
[current host architecture](ARCHITECTURE.md). These completed initial
profiles do not mark the remaining full phase 4.1/Word/performance requirements done.


<a id="shared-formatting-dialog-follow-up-2026-12-02"></a>

### Formatting dialog follow-up (2026-12-02)

The [detailed three-part sub-plan](#formatting-formatting-dialogs-delivery-plan) now tracks
individual dialog and engine requirements.

- [x] Compact native Font/Paragraph composition and neutral inactive tabs.
- [x] Native browser CSS text projection and preserved preview frames.
- [x] Built-in Dutch chrome with reversible en/nl selection and saved host preference.
- [x] Actual translated modal Cancel/light-dark checks without authored changes.
- [x] Delivered: canonical keep-with-next, keep-lines and widow/orphan rules, conditional
  persistence, layout/PDF fixtures, then working Text flow controls.
- [ ] Remaining: contextual/mirrored/outline/tab behavior, OpenType, defaults and
  full Word/visual/DPI/accessibility qualification, itemized in the sub-plan.

See [ADR-063](../../fltk-writer/docs/adr/063-native-formatting-and-dutch-chrome.md).


<a id="shared-paragraph-pagination-2026-12-03"></a>

### Paragraph pagination (2026-12-03)

- [x] SDK 0.8 keep-with-next, keep-lines and two-line widow/orphan flow over shared line boxes.
- [x] Optional style inheritance, mixed selection, explicit false and atomic history.
- [x] Conditional host v9 recovery preserving legacy-only v1-v8 bytes and SQLite schema.
- [x] Working Text flow tri-state controls and Dutch captions.
- [x] Synthetic page/chain/table/caret/selection and independent PDF checks.
- [x] Dedicated Word reference cases: seven matching cases across fifteen pages, retained as an offline baseline.
- [ ] Full paragraph/table-row/glyph parity and large-book incremental/performance gates.

See [ADR-064](../../fltk-writer/docs/adr/064-paragraph-pagination.md),
[engine policy](../../turjan-docengine/docs/PARAGRAPH-PAGINATION.md) and
[remaining detailed tasks](#formatting-formatting-dialogs-delivery-plan).


<a id="shared-practical-table-editing-and-ribbon-previews-2026-12-03"></a>

### Practical table editing and ribbon previews (2026-12-03)

- [x] Typelior ribbon previews use the styles-table canonical renderer, resolved
  styles and captions; invalidate on inheritance/history/size/density changes.
- [x] Keep unchanged preview images during ordinary typing; cover actual RGB output.
- [x] SDK 0.8.1 current-cell/indexed row and column deletion, nested ownership cleanup,
  independent neighbor carets, atomic rollback and exact Undo/Redo.
- [x] fltk-writer 0.1.1 read-only checked deletion/reveal commands; Typelior table
  tools/native menu and Dutch labels. No new persisted model fields.
- [x] Preferred column widths and draggable separators (see completed width profile below).
- [ ] Complete spanning/merged topology, cell formatting and professional pagination.

Follow the [three-part table plan](#tables-table-editing-plan).
Paragraph/OpenType/Word/performance requirements above remain open. See
[ADR-065](../../fltk-writer/docs/adr/065-table-band-deletion-and-ribbon-previews.md).


<a id="shared-complete-table-scope-and-preferred-columns-2026-12-04"></a>

### Complete table scope and preferred columns (2026-12-04)

The [full table plan](#tables-table-editing-plan) now explicitly includes
cell/table split and merge, structural selections, row/table resizing, repeated
headers, scoped properties, per-edge borders, cell fill/patterns, floating/in-flow
placement, numbered captions/cross-references, accessibility and interoperability.

- [x] SDK 0.9 preferred physical column widths, no-op/validation, band preservation,
  nested structural constraints and common layout/hit/raster/PDF cell geometry.
- [x] Reusable canvas internal-column dragging, logical hit tolerance/resize cursor,
  guide-only feedback, release-only Undo entry and Escape/revision/viewport cancellation.
- [x] Conditional host v10 recovery, exact v1-v9 compatibility and SQLite reopen.
- [x] Automatic-width reset in contextual Table tools, with Dutch caption.
- [x] Exact numeric width/distribution controls and structural selection (see next increment).
- [ ] Expanded nested/DPI/physical-input qualification and merge/split support.

Current implementation uses fltk-writer 0.1.2 and Turjan SDK 0.9.0. See
[ADR-066](../../fltk-writer/docs/adr/066-preferred-table-columns.md) and
[engine contract](../../turjan-docengine/docs/TABLE-WIDTHS.md).


<a id="shared-structural-selections-and-first-properties-2026-12-04"></a>

### Structural selections and first properties (2026-12-04)

- [x] SDK 0.10 tracked rectangular/row/column/table selection, independent views,
  quoted TSV, atomic content clear/replacement and selected multi-band deletion.
- [x] Recursive selection formatting, theme-aware overlays, row/column/corner
  gutters, Ctrl/Shift/cross-cell drag and keyboard context entry.
- [x] fltk-writer 0.1.3 entirely replaceable table context callback; Typelior native
  menu/ribbon commands and Dutch labels.
- [x] Exact numeric/distribution controls, in-flow alignment/indent and metadata;
  private native Table/Column/Alternative-text pages with one-command OK/Cancel.
- [x] Conditional host v11 persistence; preserve earlier byte profiles and schema.
- [x] Canonical span/coverage model, merge/split/refinement, retained content/references
  and tracked selections through edits/history (B.1; see ADR-069).
- [ ] Remaining property pages, row heights/headers, borders/shading, floating wrap,
  captions and full physical-input/DPI/Word/DOCX/performance qualification.

See [ADR-067](../../fltk-writer/docs/adr/067-structural-table-selection.md) and the
[detailed table plan](#tables-table-editing-plan).


<a id="shared-ordered-word-level-table-delivery"></a>

### Ordered Word-level table delivery

The [table plan](#tables-table-editing-plan) is the authoritative current
checklist: A basic editing; B merge/split (delivered); C full properties (active); D borders/
shading/styles; E pagination/floating/captions; F interoperability/production gates.
B.1 starts with common engine cell addressing, then explicit coverage and atomic
content/history semantics. Native commands follow working model/layout/recovery.
See [ADR-068](../../fltk-writer/docs/adr/068-table-grid-query-boundary.md). Pure query preparation
uses SDK 0.10.1, without a new payload or existing value-layout change.


<a id="shared-b1-delivered-2026-12-04"></a>

### B.1 delivered (2026-12-04)

- [x] SDK 0.11 unique owners/explicit coverage, rectangle closure and validation.
- [x] Atomic merge/split/shared-grid refinement, spanning band operations, nested
  content/references/attachments and exact snapshot/history semantics.
- [x] Span-aware layout/hits/selection/grid/PDF and unit-width separator geometry.
- [x] Writer 0.1.4 readonly commands; Typelior native ribbon/context/split dialog.
- [x] Conditional v12 SQLite payload, installed consumers and Word-backed limited
  ownership/content/physical-width reference proof.
- [x] B.2 table split/join, preserving stable owners and multi-window history.
- [ ] Remaining property/style/pagination/interop gates.

See [ADR-069](../../fltk-writer/docs/adr/069-cell-spans-merge-and-split.md) and the
[authoritative checklist](#tables-table-editing-plan).


<a id="shared-c1-vertical-cell-alignment-2026-12-04"></a>

### C.1: Vertical cell alignment (2026-12-04)

- [x] Engine 0.12 owns top/center/bottom per stable cell Story, structural scope,
  nested/span geometry, history and inheritance without paragraph rewriting.
- [x] Writer 0.1.6 readonly command; translated native ribbon/context and Cell
  property draft; conditional host v13 persistence with old byte profiles intact.
- [x] Synthetic model/recovery/layout/PDF/native behavior and installed consumers.
- [ ] Remaining C: row heights/resizing, custom margins, direction and width modes.

See [ADR-073](../../fltk-writer/docs/adr/073-vertical-cell-alignment.md) and the
[authoritative table plan](#tables-table-editing-plan).


<a id="shared-c2-logical-row-heights-2026-12-04"></a>

### C.2: Logical row heights (2026-12-04)

- [x] Engine 0.13 row rules/history/structural inheritance and final ancestor clips.
- [x] Writer 0.1.7 reusable readonly row command and shared visible paint/input bounds.
- [x] Typelior native Row page/ribbon/context with private drafts and v14 recovery.
- [ ] Remaining C: row/whole-table drag, distribution, margins, direction and auto-fit.

See [ADR-074](../../fltk-writer/docs/adr/074-row-heights-and-clipped-cell-flow.md) and the
[authoritative table plan](#tables-table-editing-plan).


<a id="shared-repeated-table-headers-2026-12-05"></a>

### Repeated table headers (2026-12-05)

Row properties now offers Header rows (zero disables repetition), also reachable
from the table ribbon/context size controls. It edits a private Table draft,
validates merged-boundary compatibility, preflights canonical layout and commits
one expected-revision edit. Cancel/error leaves source/history unchanged.
The engine owns prefix membership and pagination; writer owns caret occurrence;
Typelior owns controls, translations and conditional v18 persistence. See engine
TABLE-HEADERS.md and writer ADR-078. No new reusable widget or dependency is added.
The icon is original MIT SVG and shares existing theme/DPI/disabled treatment.

Full row splitting, floating tables and broad physical-input/DPI qualification
remain open. Text-to-table conversion is not yet implemented.

See [the table plan](#tables-table-editing-plan) for checked delivered items and explicit remaining gates.


<a id="shared-contextual-table-design-and-menu-images"></a>

### Contextual table design and menu images

Table layout and Table design are separate contextual pages, both hidden outside
cells. Layout keeps structure, sizing and cell alignment. Design hosts the shared
border/shading/header dialogs, five existing table presets and six appearance
flags. Native choice/check callbacks author one revision-checked property edit;
readonly is inert and Undo restores canonical and control state. These appearance
flags are independent of actual repeated-header count. No new engine property is
needed for these existing styles.

Table context SVGs use fltk-toolbar MenuIcons after complete submenu construction
and CSS application. Resolve final indices by command ID, since inserting children
into an earlier submenu shifts later numeric positions. The adapter preserves
original CSS text label type, native shortcuts/checks, and restores FLTK caption
ownership before cleanup. Use the source window screen for DPI, not monitor zero.
No application-specific ribbon CSS or custom menu painter is introduced.

Floating formatting toolbar and a live draft table preview remain open; the shared
style selector is currently a native choice, not a Word-style preview gallery.

Keep fitting tables and the insertion/control increments are recorded in the
Typelior table plan; original 1.2/1.3 completion and broader 2.2 gates remain open.


<a id="shared-architecture-and-word-cell-policy-snapshot-2026-12-07"></a>

### Architecture and Word cell-policy snapshot (2026-12-07)

- [x] Document the actual engine/widget/host separation and its graphical data flow.
- [x] Capture eight synthetic Word 16.0.20625 cell-option probes; retain hashes,
  source preservation and reviewed offline policy observations.
- [x] Correct short-fit expansion to natural glyph widths plus cluster spacing
  in SDK 0.19.1, retaining writer 0.1.14 API and checkpoint v21.
- [ ] Qualify noWrap/autofit width rules, exact font/layout agreement and general DOCX roundtrip.

The [interim report](ARCHITECTURE-STATUS-2026-12-07.md) separates
native editing/layout capability from file compatibility. General DOCX read/write,
complete review/Scheme/AI and public interactive marking/custom paint embedding
contracts are not delivered by these observations. Full incremental pagination,
rotated/floating table flow and physical-input stress remain open.


<a id="shared-recursive-nested-rows-2026-12-07"></a>

### Recursive nested rows (2026-12-07)

- [x] Reuse SDK 0.19.2 row/span fragmentation for oversized opted-in nested rows.
- [x] Preserve canonical text/IDs, all-level native headers, logical heights and existing writer input API.
- [ ] Rotated/floating flow, general DOCX interoperability and full physical stress.

See [ADR 090](../../fltk-writer/docs/adr/090-recursive-nested-row-fragments.md) and the host table plan for qualified scope. Writer remains 0.1.14; checkpoint remains v21.


<a id="shared-external-docx-reference-corpus-research-2026-12-07"></a>

### External DOCX reference corpus research (2026-12-07)

- [x] Inspect pinned LibreOffice, neurotic_docx_bench, Open XML SDK/PowerTools and POI inventories and actual test/scorer code.
- [x] Record Make or Reuse Open Source boundary and fixture licensing/provenance distinction in [ADR 091](../../fltk-writer/docs/adr/091-docx-compatibility-corpora.md).
- [ ] Admit an initial 30-document manifest, implement the declared DOCX import/export profile and run schema/semantic/Word-rendering tests.

See [the host review](DOCX-COMPATIBILITY-CORPORA.md). Research is complete; external-corpus execution and a Typelior DOCX compatibility score are not yet delivered.


<a id="shared-floating-units-and-first-external-fixtures-2026-12-07"></a>

### Floating units and first external fixtures (2026-12-07)

- [x] SDK 0.19.3 atomic reanchor/move/resize/wrap/z-order command for existing image/text/table-containing frames, with model/history/recovery and installed-core evidence.
- [x] Opt-in offline qualification of three pinned external DOCX fixtures and cache corruption/path/expectation guards.
- [ ] Common physical placement/exclusion, floating-table layout, native selection/dragging and Word import/export mapping.

See [ADR 092](../../fltk-writer/docs/adr/092-shared-floating-placement.md) and [the ordered host plan](#floating-floating-units-shared-foundation-and-delivery-plan). Current rendering still rejects anchored objects; fixture qualification is not a DOCX compatibility score.


<a id="shared-initial-docx-importexport-sdk-020-2026-12-07"></a>

### Initial DOCX import/export (SDK 0.20, 2026-12-07)

- [x] Optional headless `turjan::docx`: bounded OPC/ZIP/XML import and export of the declared strict profile (text, styles, character/paragraph properties, one section, ordinary/nested/merged tables, bookmarks), with structured unsupported/normalization reports. See [ADR 093](../../fltk-writer/docs/adr/093-docx-interchange-component.md) and the [engine profile](../../turjan-docengine/docs/DOCX-PROFILE.md).
- [x] Semantic roundtrip, independent ZIP/XML, hostile-package, 400 deterministic damaged-XML mutation and pinned-fixture tests; 1200 mutations also clean under MSVC AddressSanitizer.
- [x] Word 16.0.20625 opened, saved and PDF-exported two synthetic exports; the strict importer reads Word's resaved copies with equal semantics.
- [x] Typelior Open/Save As with omission approval and atomic destination handling (D1); the D2 preservation/file-association review remains open.
- [ ] Remaining DOCX feature, corpus and platform gates follow the DOCX plan; no overall compatibility score is claimed.

Completes the engine half of 4.2's initial profile; it is not general Word compatibility. See [QUALITY.md](QUALITY.md) for evidence and limits.


<a id="shared-docx-opensave-as-in-typelior-and-the-step-plan-2026-12-07"></a>

### DOCX Open/Save As in Typelior and the step plan (2026-12-07)

- [x] SDK 0.20.1: `Edit::replace_document` (atomic, undoable, ID-frontier safe) and `DocxOptions::first_id`; installed-consumer symbol check.
- [x] Typelior File menu: Open DOCX, Save, Save as DOCX with native choosers, replacement confirmation, omission dialog, atomic save, title/status, Dutch and English; headless workflow test and native smoke stage.
- [x] Normalizations that keep the visible result are information: autofit tables, theme colors, character styles (flattened).
- [x] [DOCX chapter](#docx-docx-support-plan): ordered steps D2-D14 with gates; table interchange status in the table plan, section F.
- [ ] D2 correctness/usability, followed by the coordinated feature increments in [Current execution order](#shared-current-execution-order). Detailed gates stay in the DOCX, table, formatting and floating plans.

Typelior's DOCX path is not remembered across sessions and import/export run on the GUI thread; both are listed in the plan.


<a id="shared-planning-consolidation-2026-12-07"></a>

### Planning consolidation (2026-12-07)

The overview and execution order supersede older "next" recommendations in the
dated records. All main phases, detailed plans and phase-delivery journals are
consolidated in this document; obsolete files are removed and their links updated.
No code or acceptance result changed in this planning alignment. Existing phase
IDs, TABLE:1.2/1.3/2.1/2.2 and DOCX:D0-D14 remain stable. DOCX file safety, retained
autofit grids and theme fallbacks are first; table-width agreement and the known
rotated-input instability follow before the next major feature slice.


<a id="stage2-phase-2-results-and-phase-3-entry-gate"></a>

### Phase 2 results and phase 3 entry gate

Verified on Windows x64, MSVC 19.44 Release, 2026-11-28. Phase 2's scoped model
foundation, library qualification and early architecture experiments are complete.
This does not mean a complete rich-text editor or Word-compatible engine exists.
The [writer roadmap](#shared-implementation-roadmap--three-levels) separates subsequent work.

| Deliverable | Actual result | Remaining boundary |
| --- | --- | --- |
| Positions/history | UTF-8 byte positions, grapheme boundaries, live affinity ranges and exact undo/redo | Caret/IME and visual navigation follow layout |
| Style/page inputs | Resolved paragraph formatting with provenance; physical twips | Mixed runs and cascading styles remain unimplemented |
| Bookmarks/fields | Revisioned IDs/anchors; REF plus explicit-context PAGEREF/PAGE/NUMPAGES | Rich inline fields and actual pagination pending |
| Unicode profile | utf8proc 2.12.0/data 18 aligned with HB 15.2; upstream 9/9 | Bidi/itemization/line breaking require their own qualification |
| Shaping/font reuse | Pinned HarfBuzz 15.2 and FreeType 2.15, independent static builds; headless probe 1/1 | Production adapter and fallback pending |
| Rendering/PDF reuse | Cairo 1.18.6 static build with documented small patch; producer/verifier 2/2 | Explicit pages only; no paginator or tagged PDF |
| Structure research | Table cells, anchor, note, linked frames, review range; probe 1/1 | Topology must enter canonical state before UI use |
| Word reference | Six source-hash-bound inputs; Word 16.0.20625 saved six DOCX and exported seven PDF pages; independent checks pass | Word self-roundtrip only; our importer/layout is not implemented |
| Recovery | Host-owned revision-consistent serialization/publication contract | Storage adapter/crash recovery not implemented |


<a id="stage2-executed-verification"></a>

### Executed verification

- Writer component 3/3, headless core 1/1, reinstalled core/view consumers 1/1 each.
- Typelior source and installed consumption 4/4 each, including the optional
  **offline** Word metadata check; standalone headless semantic scenarios 1/1.
- Separate typography 1/1, structure 1/1 and positioned rendering/PDF 2/2.
- Optional Word capture completed using pywin32 312. The bounded runner completed
  all six; a disposable-process safety check rejects stale/non-Word identities.
  No user documents, existing Word sessions, patient files or keys were used.
- Actual Word-resaved XML retains authored scalar text, tabs and soft breaks. PDF
  page counts/dimensions were verified and all seven content previews inspected.
  Own PDF pages/direct bitmap were also visually inspected.

The checked-in Word JSON baseline permits ordinary regression checks without Word.
Generated PDFs/images remain under build. They are reference evidence, not approved
writer layout goldens. Word's Unicode case used additional Mincho/Segoe/Aptos faces;
requested family alone does not establish comparable typography. See the
[reference protocol](../tests/reference/README.md).


<a id="stage2-what-phase-3-must-do-first"></a>

### What phase 3 must do first

Integrate ordered story/block topology into the single canonical DocumentState and
undo/history authority ([ADR-027](../../fltk-writer/docs/adr/027-canonical-stories-and-blocks.md)).
The structural experiment deliberately demonstrates why a writable Typelior sidecar
breaks undo. Do not connect that research graph directly to the application UI.

Then introduce the renderer-neutral shaped-run adapter with pinned font ownership,
line flow, initial pagination and layout-driven native painting/hit testing. Basic
DOCX import/export, true text editing, recovery, Scheme, AI providers and production
review remain later work. Performance targets, non-Windows builds, an entirely
open-source compiler toolchain and clean-machine distribution are unqualified.

Subsequent work is now underway: [phase 3.1 progress](#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered) records
the implemented canonical topology and optional directed-run shaping adapter.
The phase 2 results above retain their original scope and verification counts.


<a id="stage3-phase-3-progress-basic-layout-and-native-viewport-delivered"></a>

### Phase 3 progress: basic layout and native viewport delivered

Updated 2026-11-28. **Step 3.1's initial basic body-text profile is implemented and
qualified. Step 3.2's initial native viewport is also delivered; 4.1 is next.** The shared [roadmap](#shared-implementation-roadmap--three-levels)
tracks progress; [the profile contract](../../fltk-writer/docs/LAYOUT.md) defines
what completion means here. This is not a complete Word-compatible editor.


<a id="stage3-delivered-in-31"></a>

### Delivered in 3.1

| Area | Actual behavior |
| --- | --- |
| Canonical topology | DocumentState-owned ordered stories/blocks, nested tables, cell content, linked text-box flows, note stories and image attachment/geometry |
| History/compatibility | One text/topology undo authority; atomic closure deletion, stable IDs, exact old/late live-range restoration, story-aware joins/REF |
| Shaping | Optional installed shaping target, immutable copied font bytes, worker-local HB font/buffer, twip glyph/cluster/extent output and GDEF caret data |
| Paragraph analysis | FriBidi paragraph levels/per-line reorder, basic script itemization and explicit whole-grapheme ordered font fallback |
| Line/page flow | Unicode opportunities, greedy/emergency grapheme fitting, LTR tabs, soft/empty lines, indents, spacing, alignment/word justification, real automatic/explicit page flow |
| Geometry queries | Retained line/page/glyph output, grapheme caret stops, GDEF/marked approximate ligature positions, hit testing and reversed/bidi selection boxes |
| Shared output | Same LayoutResult to direct bitmap and PDF, without renderer shaping or repagination |


<a id="stage3-verified-evidence"></a>

### Verified evidence

Windows x64, MSVC 19.44 Release:

- Typelior source/installed app suites: **5/5 each**; installed-core standalone
  semantic/structure suite: **2/2**.
- Writer component **3/3**, headless core **1/1**, installed core/view consumers
  **1/1 each**; optional installed directed-run consumer **1/1**.
- Installed layout suite **5/5**: paragraph/geometry scenarios, two upstream Unicode
  18 bidi conformance executables, canonical output producer and independent PDF
  verifier. Source/data/font/tool pins are in tests/layout/source-manifest.json.
- Independent libunibreak **6/6**, including all **19,338** Unicode 17 line cases.
- Pinned output: **four pages, 55/55/51/1 lines**, independently extracted from PDF;
  **80** unchanged combining sequences, embedded fonts/ToUnicode and first-page
  direct-vs-Poppler ink bounds within two pixels in all **55** line regions.
  All four PDF pages were visually inspected.
- Synthetic fonts verify actual whole-grapheme fallback plus the difference between
  an authored GDEF one-third ligature caret and a marked approximate subdivision.

Counts describe separately configured suites, not an inflated total of independent
features. No representative performance result or Word layout equality is claimed.
The old poc/structure sidecar remains historical research; production topology is
now the real canonical model and its public-API tests.


<a id="stage3-explicit-boundaries-and-next-step"></a>

### Explicit boundaries and next step

The qualified profile records Unicode 18 for graphemes/HB/bidi and Unicode **17**
for line breaks (ADR-028/029). Newly assigned-script behavior and a future line-data
upgrade require separate qualification. It does not claim universal Unicode 18
layout support. The base font fixture is Liberation Serif with exact pinned bytes.

Initial layout rejects tables/objects/inline fields, RTL tabs and justified tabs
rather than silently omitting or misdrawing them. Canonical rich topology exists;
actual table/frame/note/wrap/field layout remains later work. Styled runs, exact
line-spacing rules, full script-extension tailoring, keep/widow/orphan behavior,
sections, hyphenation, optimal breaking and incremental caches are still open.

Step **3.2** now adds a layout-driven native page viewport with scroll/zoom, page
drawing and hit testing over this canonical output. The diagnostic view remains
separate. This provides read-only text selection; typing/IME remains step 4.1.
DOCX roundtrip, recovery, IME, Scheme/AI providers and production review remain in
later roadmap phases. Detailed setup and artifacts are in [layout tests](../tests/layout/README.md).

The initial profile also rejects non-LF break controls and discretionary soft
hyphens with source intact; their bidi/rendered-break semantics need a later
qualified profile. These are explicit support limits, not silent data loss.


<a id="stage3-delivered-in-32-2026-11-28"></a>

### Delivered in 3.2 (2026-11-28)

- Optional installed paged-view and renderer components, separate from core and
  diagnostic view. One production Cairo/FreeType bridge now serves native display,
  RGB and embedded-font PDF; the earlier test-only duplicate was removed.
- Shared background LayoutSession, one coalesced pending snapshot, cooperative
  cancellation, current-revision publication/error recovery and joined lifetime.
- Independent native view/window scroll, .25..4 zoom, fit width, page hits and tracked
  mouse/drag selection; per-view RGB LRU bounded at 16 MiB. Workspace light/dark
  leaves white paper and authored layout unchanged. Device-density sampling is
  implemented; the measured screen fixture ran at device scale 1.0.
- Typelior defaults to paginated preview with four compiled unmodified Liberation
  Serif 2.1.5 faces, real bold formatting, multi-page content and an authored break.
  Fixed fonts stabilize preview/references; a future general resolver must support
  installed and document fonts with explicit substitution reporting.

Windows/MSVC Release: source/installed app **5/5 each**, component **3/3**, installed
viewport **2/2**, updated production-renderer/layout suite **5/5**, and core-only
consumer from the full SDK **1/1** with all optional package discovery disabled.
The viewport fixture exports three pages and checks all **55** first-page screen
line regions against an independent Poppler PDF raster within three device pixels.
PDF fonts/Unicode and **80** exact combining sequences are verified independently.
The four-page canonical proof still extracts **55/55/51/1** lines. Native screenshots
and PDF-derived previews were visually inspected.

Architecture, ownership and geometry are in writer's [VIEWPORT.md](../../fltk-writer/docs/VIEWPORT.md);
[viewport setup/artifacts](../tests/viewport/README.md) documents the test producer.
This does not establish Word parity, representative performance, other platforms,
rich-object painting, DOCX IO or complete editing. Raster sampling is on the GUI
thread; layout is background full recomputation. Next is **4.1 input/editing/recovery**.


<a id="stage4-phase-41-progress---initial-editor-and-typelior-application"></a>

### Phase 4.1 progress - initial editor and Typelior application

Updated 2026-11-29. Basic editing/recovery and the first application shell are
implemented. Step 4.1 remains **in progress** because platform input qualification
and navigation refinements are still open. The [roadmap](#shared-implementation-roadmap--three-levels)
contains the shared checkboxes and current position.


<a id="stage4-delivered"></a>

### Delivered

- Headless TextEditor over canonical transactions: tracked selections, UTF-8/
  grapheme deletion, multi-paragraph replacement, hard/soft breaks and typing groups.
- Native FLTK keyboard/composition adapter, plain clipboard, caret/reveal and basic
  navigation, with current-revision hit geometry and stale composition rejection.
- One central Typelior page view, native menus/reused toolbar, whole-paragraph
  bold/italic/point-size/alignment, zoom/status and actual shared extra windows.
- Office light/dark fltk-css presentation and copied host-translated labels without
  changing authored layout. Complete catalogs are not bundled.
- Validated checkpoint/frontier import plus background versioned SQLite recovery:
  coherent commits, recent history, explicit corrupt-head fallback and stale writer
  protection. Normal startup restores one local working document or starts empty.


<a id="stage4-automated-evidence"></a>

### Automated evidence

Windows x64, MSVC 19.44 Release, 2026-11-29:

| Configuration | Result |
| --- | --- |
| Component contracts/example | 3/3 |
| Installed native viewport/input/screen-PDF | 3/3 |
| Canonical layout/output/independent PDF | 5/5 |
| Typelior source Release | 8/8 |
| Typelior installed writer package | 8/8 |
| Core-only consumer from full SDK with optional discovery disabled | 1/1 |

The recovery executable verifies a complete graph roundtrip, latest coalesced
revision, retained-row count, IO/foreign-file failures, corrupt-head fallback and
stale writer rejection. A separate test starts the actual application twice with
an isolated path. Between runs a SQLite writer exits abruptly before COMMIT;
its partial row remains invisible and the next application restores/extends the
complete saved revision. No default user recovery, ZC4 data, keys or system
clipboard is used in tests. The native application screenshot was visually inspected.


<a id="stage4-remaining-qualification"></a>

### Remaining qualification

Real Windows IME/dead-key candidate UI, cancellation/CJK fallback coverage,
external system clipboard, visual-bidi/word navigation and queued vertical keys
while layout is pending remain open. Tests qualify the FLTK adapter, not those
OS interactions. Disk-full/power-loss hardware fault injection, other platforms,
clean-machine packaging and mixed character runs remain later work; DOCX open/save followed on 2026-12-07 (see [DOCX chapter](#docx-docx-support-plan)).

Current architecture: [editing](../../fltk-writer/docs/EDITING.md) and
[host recovery](RECOVERY.md). The independent engine repository migration is now qualified below; the
pre-extraction evidence above remains its documented baseline. No Word parity or representative performance claim is made.


<a id="stage4-engine-extraction-qualified-2026-11-29"></a>

### Engine extraction qualified (2026-11-29)

Canonical engine implementation now lives in turjan-docengine with turjan headers,
namespace and separate core/shaping/layout/renderer exports. fltk-writer owns only
widgets and source-compatibility forwards; Typelior headless modules consume the
engine directly. [ADR-033](../../fltk-writer/docs/adr/033-independent-engine.md)
records the tested baseline and migration boundaries.

Post-extraction Windows Release results: minimal engine 1/1; full engine 1/1;
isolated core consumer from full SDK 1/1; independent widgets against installed
engine 2/2; legacy core/view consumers 1/1 each; headless model 3/3; shaping 1/1;
layout/PDF 5/5; native viewport/input 3/3; source and installed Typelior 9/9 each.
The moved standalone libunibreak wrapper also passes 6/6. Configuration counts are
separate suites, not a sum of independent features.

The added ninth application test reads the preserved synthetic SQLite checkpoint
and compares all 1,389 canonical bytes captured before extraction. The immutable
fixture/manifest is bundled for repeatability; no real recovery/patient file is used.
It remains schema/payload v1 with the same identities and allocator frontier.
Namespace/ABI changes require rebuilt binaries, not a stored-data conversion.
Step 4.1's existing platform/input qualification remains open.


<a id="stage4-typing-repaint-corrected-2026-11-29"></a>

### Typing repaint corrected (2026-11-29)

Published page pictures/tiles stay visible during background layout; stale hit
geometry remains disabled. New results invalidate measured old/new glyph ink and
intersecting tiles only. Caret/selection use separate rectangular damage, and idle
polling/offscreen edits no longer repaint the visible canvas. See
[ADR-034](../../fltk-writer/docs/adr/034-incremental-repaint.md).

The Windows installed-package viewport suite now passes 4/4, including the new
native repaint scenario. Its short first-line insertion paints 1,808 of 622,336
logical pixels (about 0.3%) and retains 1,632,768 of 1,829,376 cached RGB bytes
before replacement tiles are drawn. These are fixture observations, not general
latency/long-document targets. Pending exposure is pixel-identical to the old
page; partial rendering equals a forced full paint after wrap/delete/history,
large glyphs, page dimensions and selection. Offscreen/idle changes cause no
canvas repaint, and timer cursor blinking stays local.

Canonical layout/PDF remains 5/5, including an actual-outline bound check with
a deliberately raised glyph. Source and installed Typelior remain 9/9 each. Input-platform
qualification and incremental background shaping/pagination remain open.


<a id="stage4-themed-selection-and-paragraph-alignment-2026-11-29"></a>

### Themed selection and paragraph alignment (2026-11-29)

Selections now fill their logical boxes with the FLTK widget selection color and
contrasting glyphs. Office light uses #0066cc, dark uses #4774a8; a pale custom
accent automatically uses dark glyphs. Cairo paints exact positioned glyphs with a
temporary palette; both tile variants share the 16 MiB RGB LRU. Canonical layout,
authored styles and ordinary raster/PDF colors remain unchanged. Light/dark/pale
native captures were inspected in addition to actual interior pixel checks and
partial/full equivalence after selecting/clearing.

Left/center/right/justified toolbar/menu commands apply to all selected body
paragraphs in one transaction. Reversed ranges and a selection ending at the next
paragraph's start are handled explicitly. The smoke scenario invokes real buttons,
checks paragraph targets/atomic undo and centered canonical glyph geometry, plus
the actual CSS accents reaching the writer. Character-format commands retain the
initial active-whole-paragraph scope.

Windows Release checks pass: native viewport/input/repaint/screen-PDF 4/4, canonical
layout/PDF 5/5, source and installed Typelior 9/9 each. Semantic hyperlinks and native
image clipboard insertion are still planned, now explicit in roadmap 4.2 and 6.1.
Real OS input qualification, rich layout and representative performance remain open.


<a id="stage4-neutral-scrollbars-and-logical-word-commands-2026-11-29"></a>

### Neutral scrollbars and logical word commands (2026-11-29)

Light/dark Office CSS now gives native scrollbars separate neutral track,
thumb/arrow-button and arrow colors. Scrollbars no longer inherit the text-selection
blue accent. Native interaction/painting is reused; no custom scrollbar component
or document change is introduced. Both full-window smoke captures were inspected.

Ctrl+Left/Right and Ctrl+Shift+Left/Right now invoke the shared headless word command.
It uses pinned utf8proc categories and complete graphemes, bridges internal straight/
curly apostrophes, skips Unicode spaces/empty paragraphs and stops at tables.
Existing selections collapse toward motion unless extending. It works while layout
is pending, changes no authored revision/history and preserves other views' carets.
This is basic logical token movement; full dictionary/UAX29 and visual-bidi behavior,
pending vertical keys and drag autoscroll remain open, so 4.1 stays in progress.

Windows Release checks pass: installed headless model 3/3; native viewport/input/
repaint/screen-PDF 4/4; source and installed Typelior 9/9 each. New scenarios cover
actual native Ctrl shortcuts plus UTF-8 combining/NBSP/ZWJ text, apostrophes,
punctuation, paragraph selection, empty paragraphs and table barriers. No user
clipboard, recovery document or Word process is used by these tests.


<a id="stage4-atomic-word-deletion-2026-11-29"></a>

### Atomic word deletion (2026-11-29)

Ctrl+Backspace/Delete now uses the shared TextEditor::erase_word command. Existing
selections delete exactly. Within a paragraph, a word/space span stops at its edge;
at that edge, one adjacent paragraph separator is removed. This preserves empty
paragraphs and neighboring words that navigation alone may skip. Table/document
barriers publish no revision/history; no-op still closes a preceding typing group.
Original live range registrations are retained for exact caret/selection restoration.

The new core-only word-deletion executable checks Unicode combining/ZWJ text,
curly apostrophes, TAB/NBSP, punctuation, soft LF, indentation, paragraph identity/
style, reversed selections, bookmark/other-view maps and no-op/invalid directions.
Native keys include Windows DEL-byte payloads, compose reset, read-only consumption,
cross-window undo/redo and conservative paragraph joins. Windows checks pass:
installed headless model 4/4; native viewport/input/repaint/screen-PDF 4/4; source
and installed Typelior 10/10 each. No stored fields, SQLite schema or dependencies
changed. Real OS IME/dictionary/visual-bidi qualification remains open.

Next larger priority is the first editable-table and inline-image slice, building
on canonical structure. Cell layout/editing and image resources/paste are still
planned. Advanced table splitting, floating images and text wrap follow that slice;
it need not wait for every remaining 4.1 keyboard/platform or typography task.


<a id="stage4-first-editable-rectangular-tables-2026-11-29"></a>

### First editable rectangular tables (2026-11-29)

Insert/Table and Table/Delete table are usable through the actual app. Body caret
insertion splits before the suffix and enters the first cell; text/Enter and plain
clipboard projections stay in one cell story. Tab/Shift+Tab navigate row-major,
vertical movement retains the physical column and alignment works within the
selected cell. Structural edits undo atomically and preserve registered ranges.

Canonical layout now measures equal columns with automatic row heights, 5.4 pt
padding and 0.5 pt grid. Whole rows paginate together. RGB and embedded-font PDF
reuse those boxes and exact glyph geometry; changed grids participate in existing
tile damage. The two-page 12x2 PDF and native shell captures were visually inspected.

Windows Release results: standalone headless 5/5, layout/independent PDF 7/7,
native viewport/input/repaint/PDF 4/4, source and installed app 11/11 each. The
existing frozen 1,389-byte recovery payload remains byte-identical. An additional
isolated edited-table store reopens, edits and flushes successfully. No user
document, recovery database, system clipboard or Word session is used.

Qualification observation: an early app-smoke run once failed its cell-caret
assertion after table removal/undo. Added immediate/after-layout caret diagnostics;
no underlying cause has been established. The current source smoke passed eight
consecutive runs and installed smoke forty consecutive runs, plus both final full
app suites. Keep this observation open if it recurs; passing repeats are not an
explanation or proof that a timing defect was fixed.

Limits: equal columns only, whole rows only, no merged/nested table layout or
cross-cell/whole-document rich selection. Oversized rows and cell page-break-before
reject. Dialog dimensions are 1..16 (core API 1..64). Inline image resources/layout/
paste remain the next part of this slice. Steps 4.1 and 6.1 remain in progress.


<a id="stage4-owned-image-resource-foundation-2026-11-29"></a>

### Owned image resource foundation (2026-11-29)

The first image substep adds bounded owned RGBA8 resources to canonical anchored
images, with copied caller buffers, shared immutable snapshot/history allocations,
structural deletion/undo and independent deep checkpoint import. No native surface,
GUI pointer or external file reference is stored. Pixel and twip dimensions remain
distinct. Core remains free of image codec and SQLite dependencies.

Typelior reads prior v1 checkpoints and conditionally emits payload v2 only for
objects with pixels; SQLite schema/CAS policy and image-free v1 bytes are unchanged.
Old binaries cannot read v2; mixed-version recovery use is not supported. The
existing 64 MiB total cap includes raw pixels. Compression and encoded source
preservation are still open decisions.

Qualification is limited to resources/history/isolated recovery. Inline image line
flow, painting, authoring UI and clipboard negotiation are still pending; object
layout continues to reject instead of hiding unsupported image content.

Windows Release results after rebuilding ABI consumers: headless model 6/6,
canonical layout/PDF 7/7, native viewport/input/repaint/PDF 4/4, source app 12/12
and installed app 12/12. The engine's own document contract also passes 1/1.
The frozen v1 checkpoint remains byte-identical; no new C++ compiler warnings
were found in these build logs (existing MSBuild intermediate-path warnings remain).


<a id="stage4-reusable-native-ribbon-introduced-2026-11-29"></a>

### Reusable native ribbon introduced (2026-11-29)

fltk-ribbon now builds independently with native groups/pages, copied captions,
retained contextual page ownership, overflow pulldown, horizontally scrollable
groups and collapsed mode. Source/installed native contracts pass 1/1 each.
The component requires only C++17 and FLTK, with no engine/CSS/toolbar dependency.

Typelior defines Home/Insert/View and contextual Table tools. Native buttons call
existing app commands; canonical state updates history/format values and table
availability. Ctrl+F1 collapses/expands and F6 focuses tabs; workspace bounds change
without changing authored revisions/layout. Original SvgButton icons and Office
CSS are supplied by the host. Light/dark and 600-pixel overflow captures were
visually inspected. Runtime translation refreshes native tab/button captions.

No storage/schema/engine behavior changes. Table nesting, row/column operations,
custom widths/merges, image layout/input, key tips, accessibility qualification
and full Office-equivalent controls remain open. Existing native editing platform
qualification and the recorded intermittent caret observation also remain open.

Source and independently installed Typelior suites both pass 12/12. Installed
ribbon discovery is exercised through its exported CMake target, not source files.


<a id="stage4-table-rowcolumn-insertion-2026-11-30"></a>

### Table row/column insertion (2026-11-30)

Table tools and Table menu now insert rows above/below and columns left/right.
Surviving cell/story/paragraph IDs and content remain unchanged. New cells inherit
adjacent paragraph formatting, and the corresponding new cell receives the caret.
Each command undoes atomically to the original selection; late-created carets use
neighbor inverse maps. Existing v1 checkpoint encoding is unchanged.

Qualification covers headless identity/order/history/bounds, cross-window and
read-only view wrappers, partial/full grid paint after changed equal widths, actual
four ribbon callbacks plus typing/undo, and a grown 3x3 SQLite recovery roundtrip.
Nested table layout/editing, row/column deletion, merges and custom widths remain
open. This does not complete Word table parity.

Windows Release checks pass: installed headless 6/6, canonical layout/independent
PDF 7/7, native editing/repaint/screen-PDF 4/4, source and installed app 12/12 each.
Contextual Rows/Columns controls were visually inspected in the actual app capture.
The pre-extraction recovery fixture remains byte-identical. No new C++ compiler
warnings were found; the prior MSBuild intermediate-path warnings remain.


<a id="stage4-nested-tables-delivered-2026-11-30"></a>

### Nested tables delivered (2026-11-30)

Insert/Table now works inside a cell. Inner typing, row/column tools, deletion and
shared history target the inner owner, with exact undo to the parent caret and
Tab exits into parent prefix/suffix. The editor rejects a seventeenth table level.

Canonical measurement recursively uses parent content widths, stacks inner rows
and expands the containing outer row. The outer row paginates intact; overly tall
rows, narrow columns, cell page breaks and excessive depth reject explicitly.
Deepest-cell hit testing prevents parent cells from taking inner clicks. Existing
Cairo clipping/grid and native dirty-region rendering use the same rectangles.

The nested fixture independently verifies text and four cell ink envelopes in PDF
versus direct raster. Model/native tests cover inner ownership and undo, while
the actual app exercises insert/type/remove/undo and offers a nested capture.
A grown 3x3 store with an inner 1x1 table reopens with both texts/owners retained.
No stored field/schema or v1 payload changes. Merges, custom widths, row/column
deletion, row splitting and rich table-wide text selection remain later work.

Windows Release checks pass: headless 6/6, layout/independent PDF 7/7, native
editing/repaint/screen-PDF 4/4 and source/installed app 12/12 each. The nested PDF
and actual nested Typelior capture were visually inspected. No new C++ compiler
warnings were found; the old MSBuild intermediate-path warnings remain.


<a id="stage4-functional-home-fontstyleparagraph-controls-2026-11-30"></a>

### Functional Home font/style/paragraph controls (2026-11-30)

Home now offers actual Serif/Sans/Mono choices, an editable/menu point-size control,
six paragraph-style presets and three gallery buttons, selected-paragraph B/I and
alignment, relative indentation and a native spacing/indent dialog. Mixed values
reflect the complete target range; typed size text survives polling until Enter.
Cancel changes nothing; Apply publishes one atomic property update. Translation
refreshes dropdown/gallery captions and copied tooltips. Source policy and native
callbacks share canonical history; explicit page breaks survive preset application.

The three font families use twelve unmodified pinned Liberation 2.1.5 OFL files.
Normal builds verify the local hashes and embed them; font bytes are initialized
once and shared. A real styled PDF contains embedded Serif/Sans/Mono faces and
ToUnicode, independently inspected with pypdf and rendered with Poppler. Optional
light/dark/narrow captures and the PDF first page were visually inspected.

Scope remains whole touched paragraphs and resolved copied presets. Character runs,
word-only formatting, underline/color/highlight, linked style definitions, automatic
next-style and a complete font browser are not implemented by this slice. No
canonical field, checkpoint version, SQLite schema or engine/widget API changes.
The existing frozen v1 checkpoint remains the exact-byte compatibility gate.

Windows Release qualification passes: source app 13/13, separately installed app
13/13 and standalone headless policy/model 7/7. The optional actual-controls PDF
proof passes with all three families embedded and Unicode extraction retained.
Latest light/dark/narrow captures and the independently rendered PDF were reviewed;
the active Title caret correctly reports Sans 28 pt and the Title preset. Native
modal Cancel/Apply, fractional sizes, mixed state, translated captions and exact
Sans bold/Mono bold-italic faces are exercised. No new C++ compiler warnings were
found; existing MSBuild intermediate-path warnings remain. No user documents,
normal recovery store, patient data, system clipboard or Word session were used.


<a id="stage4-reusable-ribbon-foundation-adopted-2026-11-30"></a>

### Reusable ribbon foundation adopted (2026-11-30)

Home now uses measured columns, native split Paste/menu, a real preview-button
Gallery, caption settings launcher and adaptive group priorities. Styles, Paragraph
and Font compact at narrow widths and open their same controls in a bounded panel.
No second values/callback state or document model is introduced. Existing commands,
formatting policy and undo remain authoritative. Close/Escape dismiss panels;
modeless outside-click dismissal remains future work.

Fourteen pinned MIT Fluent System Icons replace the small original asset set.
Original SVGs, revision, SHA256, license and notice are local; CMake verifies/embeds
without fetching. Existing SvgButton and Fl_Css_Widget supply DPI-aware images and
hover/checked/active chrome. Stylesheet lifetime now explicitly exceeds widget
lifetime. Absolute CSS configure dependencies prevent stale compiled theme data;
parse failures expose their real diagnostic. fltk-cell was inspected and excluded
because it provides data-cell drawers/editors rather than widget layout.

Windows Release qualification passes: ribbon source/installed contracts 1/1 each;
Typelior source/installed app 13/13 each. Actual wide/light/dark/narrow/font-panel
captures and the production PDF were inspected; the optional three-family embedded
font/Unicode PDF proof passes. Native menu cancel, panel action/Escape, retained
values and exactly-once destruction are exercised. The app changes its real font
from the compact panel, undoes the canonical edit and restores wide controls.
No patient data, system clipboard, user recovery or Word process is accessed.

Installed-font selection, character runs/selected-word formatting, actual linked
styles and table-column resize remain open. This is foundation delivery, not full
Office behavior/appearance, cross-platform, screen-reader or clean-machine proof.


<a id="stage4-flat-style-gallery-and-expanded-grid-2026-11-30"></a>

### Flat style gallery and expanded grid (2026-11-30)

Home now uses six flat GalleryItem previews with independent samples/captions,
selection/hover frames and fixed paging/expand arrows. Its separate style choice
is removed. The expander opens the same six items in a grid, with arrow focus,
Enter/Space activation and outside/Escape cancellation. Native UI glyphs illustrate
style appearance; they do not assert exact document-font shaping or inheritance.

The reusable Gallery composition requires API 0.2; all consumers are rebuilt against
the matching SDK. Scoped outside dispatch chains/restores the host, preserves native
menu grabs/modals and works inside compact group panels. The older group panels
still use Close/Escape. Native tests qualify ownership, widths, cancellation,
exactly-once activation and nested lifetime. App smoke opens light/dark grids without
an authored revision and applies/undoes Quote through the actual expander/items.

Actual strip, light/dark grid captures and the production PDF are inspected. No
engine/checkpoint/schema change or user-data/system-clipboard/Word access. Linked
style definitions, create/edit-style bottom commands and document hover preview
remain pending, alongside installed-font enumeration and character-run formatting.

Windows Release qualification passes: ribbon source/installed contracts 1/1 each;
Typelior source/installed suites 13/13 each. Latest strip/light/dark/grid/narrow
captures are visually reviewed and the actual embedded-font/Unicode PDF proof
passes. No new C++ compiler warnings were found. This qualifies the current
synthetic workflows, not full Word, other-platform or accessibility parity.


<a id="stage4-compact-ribbon-height-2026-11-30"></a>

### Compact ribbon height (2026-11-30)

Ribbon height now fits its selected page: normally 150 instead of 166 logical
pixels, with additional clearance only for native horizontal overflow. After
constructing/theming the actual view, Application calls layout_chrome to place it
immediately beneath the fitted ribbon. Subsequent height callbacks resize only
chrome/view geometry. Source/installed app tests pass 13/13 each; actual light/dark,
grid/narrow captures and the embedded-font PDF proof pass. No authored layout or
storage format changes.


<a id="stage4-selected-wordletter-formatting-and-typing-attributes-2026-11-30"></a>

### Selected word/letter formatting and typing attributes (2026-11-30)

Family/size/B/I now operate on actual selected text, including a single letter.
Caret choices remain local to the active editor until typing; explicit movement,
preset selection and undo/redo clear obsolete pending state. Alignment/indents/
spacing/presets retain paragraph scope. Mixed character values are aggregated from
effective spans, and named presets clear direct overrides atomically.

Turjan sparse spans preserve text/IDs/anchors, old snapshots and exact history.
Insert/erase/split/join retain effective styles, including right paragraph defaults
on joining. Body/cell shaping uses actual matching faces/sizes and run metrics;
selection/hits/RGB/PDF share those glyphs. Native selected painting and partial
invalidations reuse existing run comparisons. The native SDK is version 0.2 and
all static consumers rebuild; no new runtime library or download is required.

SQLite schema remains unchanged. Unstyled v1 and image-only v2 encoding stay exact;
span documents use v3 with image resources and character records. New readers accept
all three and validate the graph. The frozen 1389-byte v1 fixture stays exact.
Old binaries do not support v3; this is backward reading, not forward compatibility.

Qualification includes the eight headless model contracts, actual word/letter
callbacks/undo, compact-panel styled typing, independent-window native input/undo,
partial/full mixed-size painting and versioned recovery. The mixed body/cell fixture
checks actual font bytes, sizes, line metrics and caret geometry. pypdf independently
reads actual embedded faces and transformed point sizes; Poppler raster ink is
compared to the production raster. Selected-word screenshot and light/dark output
are synthetic optional artifacts. No user/patient data, system clipboard or Word
process participates.

Underline/color/highlight, system-font browsing, linked style definitions, paragraph-
mark semantics, joining-script boundary context and a pending-font-specific caret
height remain future work. 4.1 input/navigation/platform qualification is not declared
complete. See ADR-042 for the architecture and limits.

Windows/MSVC Release results for this delivery: source and installed app suites
**14/14 each**, headless model **8/8**, layout/independent PDF **9/9**, native
viewport/input/repaint **4/4**. Turjan full/core contracts **1/1 each** and an
installed core consumer **1/1** pass. Mixed-font PDF raster mean RGB difference is
0.852/255 with ink bounds within the two-pixel tolerance. Actual Home output proof
passes with embedded Serif/Sans/Mono and Unicode; selected-word and dark captures
and the mixed body/cell PDF are visually reviewed. Tab/trailing-space size metrics
are explicitly tested. No new C++ compiler warnings; old relocated-build MSB8028
warnings remain. These are bounded synthetic Windows results, not full Word parity.


<a id="stage4-managed-paragraph-styles-2026-11-30"></a>

### Managed paragraph styles (2026-11-30)

Format/Styles and the Styles caption launcher now edit actual document definitions.
Create/rename/change/remove/save/apply operate through one revision-checked command;
Cancel/Escape/close retain the original state. Optional properties inherit from a
base; next style controls Enter. Font/size/B/I, alignment, spacing, indents, positive
left tabs and page-break properties are supported. An illustrative native draft
preview and light/dark chrome are present. Default gallery styles use stable keys
and reflect renamed/edited definitions; custom styles apply through the manager.

Turjan owns definition identity, base/next validation, descendant/usage cache
updates and history. Split/new cells retain links; next-style splitting preserves
surviving direct spans. Definition page breaks can be removed; explicit paragraph
boundaries remain separate overrides. Removal rejects dependent definitions and
otherwise detaches usages while preserving ink. Legacy copied values stay unlinked
until explicitly applied. Plain typing never silently rewrites a definition.

Static SDK 0.3 consumers rebuild consistently; installed qualification uses a clean
rebuild. SQLite schema is unchanged; definitions use conditional v4 alongside
resources/spans and explicit links. v1-v3 encoding stays exact without definitions;
old versions remain readable but old binaries cannot read v4.

Windows/MSVC Release results: source and installed app **15/15 each**, core-only
model **9/9**, layout/independent PDF **9/9**, native viewport/input/repaint **4/4**,
engine full/core contracts **1/1 each** and installed core consumer **1/1**. Actual
manager smoke qualifies cancel, create/apply, rename/size update, delete retaining
ink and exact undo. Body/cell definition updates appear at 22 pt in the actual PDF,
verified independently; combined images/spans/definitions roundtrip v4 exactly.
The Home embedded-font/Unicode PDF proof passes and actual light/dark manager
captures are visually reviewed. No new C++ compiler warnings; old relocated-build
MSB8028 warnings remain. Tests use synthetic isolated data, never user recovery,
patient data, Word or the OS clipboard.

Direct paragraph overrides remain group-scoped and text spans remain fully resolved;
they can mask base font changes. Named character/list styles, per-property direct
precedence, custom gallery flags, templates and the remaining Word properties are
open. See [the complete style map](STYLE-CAPABILITIES.md) and
[ADR-043](../../fltk-writer/docs/adr/043-managed-paragraph-styles.md). Phase 4.1 is
still in progress; this is not complete Word style equivalence.


<a id="stage4-focused-style-editors-and-three-state-inheritance-2026-12-01"></a>

### Focused style editors and three-state inheritance (2026-12-01)

The main manager now contains metadata, resolved summaries and a larger inset paper
preview. Bottom-left Format opens real Font, Paragraph and Tabs children. Native
three-state Bold/Italic/page-break controls use checked=on, empty=off, gray dash=
inherit. The generic header-only control is shipped by fltk-css and preserves native
mouse/Space/focus behavior, commit notification and drag/hide cancellation. Tooltip
and legend explain inheritance independently of color.

Children edit copies: OK changes one private group, child Cancel preserves it and
main Cancel discards even accepted child changes. Tabs uses a native list and Set/
Delete/Clear all with distinct inherited/explicitly empty stops. Source/installed
app smoke invokes actual menu entries/controls and verifies preserved inheritance,
explicit false, other groups, history and cancellation. The asynchronous layout
wait now requires current canonical output, not merely a retained previous page;
theme identity errors include authored/result revisions for diagnosis.

Windows/MSVC results: source/installed suites **15/15 each**; CSS parser/native/
tri-state contracts **3/3** and a separately installed consumer **1/1**. Actual
production Home embedded-font/Unicode PDF proof passes. Main, Font, Paragraph and
Tabs light/dark captures are visually reviewed. No new C++ compiler warnings;
previous relocation-related MSB8028 warnings remain. Tests use synthetic isolated
data, never the default recovery store, patient data or OS clipboard.

No engine SDK, authored property, schema or payload changes. Remaining rich property
menu entries are disabled pending actual engine support. The exact dialog preview
uses native illustrative fonts, with complete Word/accessibility/platform parity
still unqualified. See [ADR-044](../../fltk-writer/docs/adr/044-style-format-subdialogs.md)
and the [style map](STYLE-CAPABILITIES.md).


<a id="stage4-installed-fonts-and-direct-modify-style-controls-2026-12-01"></a>

### Installed fonts and direct Modify-style controls (2026-12-01)

- [x] Share all discovered Windows family names between Home, Modify style and Font.
- [x] Load real OpenType faces lazily; retain collection indices and variable axes.
- [x] Replace background font resources without replacing document/views/history.
- [x] Add direct family/size/B/I, alignment, spacing and indent controls over the
  same private style draft, plus real OK/apply-checkbox semantics.
- [x] Replace native approximate dialog samples with canonical font/layout/raster,
  including dim surrounding paragraphs in the main editor and actual font summary.
- [x] Qualify OS selection, four actual variants, variable output and independent
  PDF/font/Unicode/point-size/raster checks; document the SDK 0.3.1 resource boundary.
- [ ] Implement underline/color/effects, richer paragraph rules and remaining style
  semantics from the [capability map](STYLE-CAPABILITIES.md).

Windows/MSVC Release: source/installed app **17/17 each**, model **9/9**, layout/PDF
**9/9**, native input/repaint **4/4**, engine full/core and installed core consumer
**1/1 each**. Home production PDF proof passes; actual main/Font light/dark and
system-font captures are reviewed. Catalog count on this machine: **281** including
bundles. Arial regular/bold/italic/bold-italic embed as distinct fonts, with Unicode
and 12/14/16/18 pt verified independently. Poppler-vs-RGB mean channel error is
**0.419/255**, and **0.255/255** for Bahnschrift wght=700.

No authored property, SQLite schema or payload changes. Font files remain OS
resources; unsupported/missing faces report errors. Other OS discovery, complete
multilingual fallback, font-substitution/embedding policies and representative
performance are not qualified. This supersedes earlier native-only dialog preview
and three-family UI descriptions; gallery thumbnails remain illustrative. Effects
from the user's screenshot are recorded as engine work, not claimed delivered.
See [ADR-045](../../fltk-writer/docs/adr/045-system-fonts-and-style-preview.md).


<a id="stage4-missing-font-variants-corrected-2026-12-01"></a>

### Missing font variants corrected (2026-12-01)

Windows/MSVC Release: source/installed app **17/17 each**, layout/PDF **9/9**, native
editing/repaint **4/4**, engine core/full and installed core consumer **1/1 each**.
Actual native Century and independently rendered PDF captures are reviewed.

- [x] Let Century and other families use bold/italic without separate real faces.
- [x] Prefer real installed variants; retain explicit engine fallback effects only
  for requested effects absent in the closest face.
- [x] Share synthetic metrics, bounds, preview, document RGB and embedded Unicode PDF.
- [x] Catch and fix Cairo FT-oblique's reversed PDF subset slant with an explicit
  shared font matrix; strengthen independent shear and pixel checks.
- [x] Qualify forced pinned-font fallback, actual Century where installed and real
  Home selection/B/I callbacks, retaining the existing four-real-face test.

Independent PDF output retains Unicode, embedded subsets and exact 12/14/16/18 pt.
Final mean RGB errors: pinned fallback **0.635/255**, Century **0.679/255**, below
the stricter 1/255 bound; actual italic matrix is verified. SDK 0.3.2 changes only
resource inputs, not the document/SQLite/payload. This supersedes the earlier
real-face-only error policy; exact Word synthesis strength/geometry is unqualified.
See [ADR-046](../../fltk-writer/docs/adr/046-missing-font-style-synthesis.md).


<a id="stage4-independent-searchable-font-chooser-2026-12-01"></a>

### Independent searchable font chooser (2026-12-01)

Windows/MSVC Release: source/installed app **17/17 each**; standalone chooser
contracts/example **2/2**, installed chooser consumer **1/1**. Actual Home embedded-
font/Unicode PDF proof and light/dark bundled/OS dropdown captures pass. The native
timer-close regression passes five consecutive focused runs. Parent draft-dialog
waits use the same bounded event-loop policy so host/timer actions complete without
requiring another physical input event.

- [x] Build a standalone FLTK/C++17 chooser with editable known-family input,
  filtered alphabetic preview dropdown, recent rows and native keyboard/scrolling.
- [x] Integrate Home/Modify style/Font with one host adapter and shared session MRU.
- [x] Render exact font-name masks lazily, bounded to 48 rows/16 MiB pixel estimate,
  without retaining preview fonts in the document catalog or advancing generation.
- [x] Qualify actual popup commit/cancel and nested modal restoration with snapshot/
  generation invariants; source/installed widget and app paths remain independent.
- [x] Record required Anathrion fully replaceable menus, interactive markers, custom
  paint/hit/drag/capture/tooltips and scoped lifetimes as an explicit future contract.
- [ ] Implement those writer hooks/two-host fixture; no public menu/marker providers
  are claimed delivered. More font grouping/accessibility/platform work remains.

No engine SDK, authored property, SQLite schema or payload changes. The new chooser
depends only on FLTK and can be used without the document engine. Actual rendering
and command/persistence decisions remain in each host. See
[ADR-047](../../fltk-writer/docs/adr/047-host-menus-and-interactive-markers.md),
[ADR-048](../../fltk-writer/docs/adr/048-font-chooser-host-adoption.md) and
[font architecture](FONTS.md).


<a id="stage4-theme-consistent-controls-and-ribbon-settings-2026-12-01"></a>

### Theme-consistent controls and ribbon settings (2026-12-01)

- [x] Fix the blank font arrow with native-scheme FLTK choice drawing.
- [x] Use an arrow cursor over font rows, insertion cursor over search and a
  palette-derived hover accent independent of selection/MRU/document commands.
- [x] Reuse one public ribbon DialogLauncher for Paragraph and Styles settings.
- [x] Reduce group section captions to about 80% while retaining action text sizes.
- [x] Qualify light/dark output, source/installed SDKs and existing app workflows.

Windows/MSVC Release: app source/installed 17/17 each; chooser native/example 2/2,
installed 1/1; ribbon native/installed 1/1 each. Home production PDF/font checks
pass. Hover targets old/new row damage and preserves snapshot/font generation.
Engine SDK 0.3.2 and stored formats remain unchanged. See
[ADR-049](../../fltk-writer/docs/adr/049-theme-feedback-and-dialog-launchers.md).
Phase 4.1 and the remaining engine/style/interface capabilities stay in progress.


<a id="stage4-flat-native-appearance-and-compact-functional-font-group-2026-12-01"></a>

### Flat native appearance and compact functional Font group (2026-12-01)

- [x] Add optional flat native scheme to fltk-css.
- [x] Reduce ribbon content/group/expanded heights to 64/88/130 logical pixels;
  shorten composed controls and align caption baselines.
- [x] Add pinned SVG font icons, underline menu, strike, sub/super, colors/highlight,
  native custom chooser, swatches, clear and simple selected-text case.
- [x] Add independent canonical properties, complete typing copies, clear/case
  history, exact font decoration/script geometry and common RGB/PDF/ink damage.
- [x] Extend private Font dialogs for definitions/direct selection and preview,
  distinguishing keep-existing/inheritance from explicit none/automatic.
- [x] Add bounded v5 appearance recovery while retaining exact legacy encodings.
- [ ] Complete advanced Word effects/menu/dialog/typography/locale/accessibility parity.

SDK 0.4 requires rebuilding static clients. SQLite schema is unchanged; old apps
reject v5 while this version reads v1-v5. Independent PDF retains 14/9.1 pt, opposite
script baselines, searchable text/color/highlight and about 0.197/255 mean RGB error.
See [ADR-050](../../fltk-writer/docs/adr/050-flat-native-font-chrome.md),
[ADR-051](../../fltk-writer/docs/adr/051-character-appearance-font-group.md) and
[limits](STYLE-CAPABILITIES.md). Phase 4.1 remains in progress.

Qualification: Windows/MSVC source/installed app 17/17 each, standalone model 9/9,
layout/PDF 9/9, native viewport 4/4 and engine core/full/installed core 1/1 each.
CSS 3/3 plus installed 1/1; ribbon source/installed 1/1 each. Exact native repaint
now covers paint-only cache updates/clear and fractional-DPI caret removal.
[Quality detail](QUALITY.md) records evidence and bounds.


<a id="stage4-native-dropdown-consistency-2026-12-01"></a>

### Native dropdown consistency (2026-12-01)

- [x] Retain FLTK widgets and unify compound-field frame, arrow size and fill.
- [x] Style actual native split/command menus with the ribbon action rules.
- [x] Clear menu press state after native cancellation, retain callback lifetimes.
- [x] Reserve separate Aa label/arrow space and paint centered group captions once.

CSS 0.1.3, fontchooser 0.1.2 and ribbon 0.3.1; no engine/checkpoint/SQLite changes.
See [ADR-052](../../fltk-writer/docs/adr/052-consistent-native-dropdown-composition.md).


<a id="stage4-color-palettes-and-font-hierarchy-2026-12-01"></a>

### Color palettes and font hierarchy (2026-12-01)

- [x] Add standalone fltk-colorchooser with native palette/button/editor contracts.
- [x] Integrate visual highlight/text palettes, shade rows, automatic/no-fill,
  optional document-reference contrast and More colors.
- [x] Provide Standard/Custom tabs, 0-255 RGB, hex, New/Current and a rectangular
  plane with accessible white/black edges, separate hue and keyboard adjustment.
- [x] Raise caption size to 90%, align its baseline with the launcher stroke.
- [x] Group native Font settings and center a natural-size exact-font preview;
  keep nested palette edits private until parent OK.
- [x] Implement book tracking/condensing, horizontal scale and custom baseline in
  canonical styles, shaping, flow, output and recovery. No inert Advanced tab.

Engine SDK/checkpoint/SQLite are unchanged. See the shared roadmap and
[ADR-053](../../fltk-writer/docs/adr/053-color-palettes-font-dialog-and-book-typography.md).


<a id="stage4-book-character-typography-2026-12-02"></a>

### Book character typography (2026-12-02)

The Font dialog now includes functional Advanced controls for horizontal scale, tracking, manual baseline and kerning policy/threshold. Shared native style/selection drafts resolve through Turjan 0.6 and the canonical preview; command routing, mixed state, typing and conditional v7 SQLite checkpoint payloads retain the same properties. See [contract, architecture, qualification and limits](../../turjan-docengine/docs/BOOK-TYPOGRAPHY.md). Paragraph direct/style dialog convergence and canonical line spacing/text-flow are the next package.


<a id="stage4-shared-paragraph-dialog-first-slice-2026-12-02"></a>

### Shared Paragraph dialog, first slice (2026-12-02)

Direct formatting and style definitions now use one private native composition
for alignment, side/first-line/hanging indents, before/after spacing, page-break
and live canonical preview. Tabs opens the existing editor; nested OK remains
private until Paragraph OK. Empty/gray means keep or inherit according to context.
Mixed state, explicit false/empty, atomic Undo and unsupported cell-break rollback
are qualified. No new engine or checkpoint/SQLite format is introduced here.
Canonical configurable line spacing and remaining text-flow rules are next;
this first slice does not claim their behavior or complete Word-dialog parity.
See [decision and next steps](../../fltk-writer/docs/adr/059-shared-paragraph-dialog.md).


<a id="stage4-repeated-header-qualification-2026-12-05"></a>

### Repeated header qualification (2026-12-05)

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


<a id="stage4-whole-table-flow-and-discoverable-controls-2026-12-05"></a>

### Whole-table flow and discoverable controls (2026-12-05)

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


<a id="stage4-simple-row-continuation-checkpoint-2026-12-05"></a>

### Simple row continuation checkpoint (2026-12-05)

Row pagination takes priority over further keyboard range selection. Engine SDK
0.18.0 / writer 0.1.12 introduce opt-in per-row permission and independent whole-line
cell cursors. Typelior adds Row properties and conditional v20 persistence. Source
IDs/UTF-8 offsets remain shared by paint, input, selection, history and PDF.

This first profile supports top-aligned horizontal direct paragraphs, automatic/
minimum height, different fonts, short/blank cells, horizontal merges and repeated
headers. It guards exact/vertical-span/nested/rotated/center-bottom/keep-next flow
instead of approximating unsupported constraints. Full recursive pagination,
physical input/DPI qualification and the other broad gates remain open.
See [table chapter](#tables-table-editing-plan), engine TABLE-ROW-CONTINUATIONS.md and writer ADR 082.
Actual validation results are recorded in QUALITY.md after test completion.

Qualification completed for this bounded profile: source/installed host 33/33
each, layout/PDF 27/27 plus final accented/soft-wrap checks 2/2, viewport 6/6 plus
final native fixture 1/1, installed core 1/1. See QUALITY.md. All broad recursive
flow/physical-input gates remain open.


<a id="stage4-cell-paragraph-link-checkpoint-2026-12-05"></a>

### Cell paragraph link checkpoint (2026-12-05)

SDK patch 0.18.1 now honors keep-next inside opt-in direct cell continuations.
It reserves feasible chains/successor starts or long-paragraph widow tails;
impossible links relax before keep-lines/widow preferences on a fresh data body.
The header reservation uses the same planner, preserving source identity and
paragraph gaps. Writer 0.1.12 needs no new ABI or source path. Existing Paragraph
properties/recovery v20 remain authoritative.

Layout/PDF qualification is 29/29, native viewport/edit/Undo is 6/6, installed
standalone core is 1/1 and both source/installed host suites are 33/33. See
QUALITY.md for the completed runs and aggregate smoke budget qualification. Recursive nested/span/other-direction flow and physical input/DPI stress
remain open; no new live Word reference is claimed.

Cell-link qualification is complete: source/installed host 33/33 each,
layout/PDF 29/29, native viewport 6/6, installed core 1/1, plus three consecutive
system-font smoke runs. The expanded aggregate smoke budgets are now consistent
at 90s; current-revision assertions and short publication deadlines remain.
See QUALITY.md for measured runs, initial cap failures and exact limits. Nested/
vertical-span/direction flow and physical-input stress remain separate open gates.


<a id="stage4-nested-row-band-continuation-2026-12-06"></a>

### Nested row-band continuation (2026-12-06)

- [x] Measure direct lines/intact immediate-child bands as source-local geometry units.
- [x] Continue opted-in outer rows between child bands, repeat nested headers with
  outer headers, preserve logical child sizing and parent/child hit ownership.
- [x] Honor fitting child keep-together and paragraph links to a child start.
- [x] Add source/PDF/native/recovery cases, including atomic child spans/rotated text.
- [x] Qualify source/installed/native results and record them in QUALITY.md.
- [ ] Split recursively inside child bands, continue outer vertical spans and other
  outer alignment/direction profiles; complete physical-input/reference campaigns.

This completes a bounded part of 1.2/1.3, not those broad gates. Every child band
with its repeat prefix and parent margins must fit fresh after outer headers.
Public ABI/model/recovery v20 remain unchanged; SDK behavior patch is 0.18.2.

Nested-band qualification: source and installed host **33/33** each, layout/PDF
**31/31** plus final independent-sibling nested cases **2/2**, native viewport
**7/7**, installed standalone core **1/1**. The Row help is translated and a
pre-existing accent typo in the oversized-line Dutch error is corrected. Final
source/installed UI checks after that translation repair are recorded in QUALITY.md.


<a id="stage4-connected-vertical-span-pages-2026-12-06"></a>

### Connected vertical-span pages (2026-12-06)

- [x] Continue connected outer spans between whole logical data rows, retaining
  canonical owner cursors, repeated headers and intact child row units.
- [x] Require permission for every connected row; preserve original measured heights
  while allowing physical terminal-tail/final-flexible-row growth.
- [x] Protect flowed row/corner handles and preserve complete widths during separator
  dragging when the spanning owner's start row is on an earlier page.
- [x] Add source/PDF/native/recovery qualification scenarios.
- [x] Qualify source/installed/native campaigns and record evidence in QUALITY.md.
- [ ] Split an individually oversized logical row inside a connected span, recursively
  split child bands, extend rotated outer flow and physical/reference tests.

This completes a bounded part of 1.2/1.3. All connected rows must opt in, use
flexible height and have measured height that fits fresh; outer flows remain top-
aligned/horizontal. A failing fresh plan rejects explicitly without source edits.
SDK is 0.18.3, writer is 0.1.13; public ABI/model/checkpoint v20 are unchanged.

Connected-span qualification: source host **33/33**, final installed host **33/33**,
final layout/PDF **33/33**, final installed viewport **8/8** and installed core
**1/1**. The first-prefix/kept-paragraph and exact separator-bottom regressions
are included. See QUALITY.md for final artifact/log paths and source-versus-final
input-path qualification. Broad 1.2/1.3 and physical-input gates remain open.


<a id="stage4-continued-cell-vertical-alignment-2026-12-06"></a>

### Continued-cell vertical alignment (2026-12-06)

- [x] Observe center/bottom behavior in four isolated synthetic Word row/span cases.
- [x] Normalize measured alignment slack and align chosen content inside each
  physical occurrence, including nested frames/headers and source-end carets.
- [x] Reuse existing cell properties, named source ownership and recovery format.
- [x] Qualify source/installed/native/PDF tests and record final evidence.
- [ ] Continue oversized logical-row/child-band flow, rotated outer content and
  full physical multi-window/DPI/reference qualification.

The short marker remains one source occurrence on its original page, matching
this Word observation. Exact fonts, minimum-row conversion and full page packing
are not certified as Word-equivalent. SDK 0.18.4 has no ABI/model/checkpoint change;
writer remains 0.1.13. Broad 1.2/1.3 and physical-input gates remain open.

Alignment qualification: source and installed host **33/33** each, layout/PDF
**35/35**, final alignment/Word-observation/Undo subset **2/2**, installed native
viewport **9/9**, installed core **1/1**, and four newly captured Word reference
cases. See QUALITY.md for artifact paths, observed scope and remaining limits.


<a id="stage4-tall-span-row-flow-and-rowcell-property-controls-2026-12-06"></a>

### Tall span-row flow and row/cell property controls (2026-12-06)

- [x] Continue inside a flexible logical row taller than the page within a connected span.
- [x] Preserve source bytes, logical height and repeated headers, including blank minimum tails.
- [x] Aggregate mixed row rule/height/split values without homogenizing scope changes.
- [x] Add Previous/Next row/column navigation and cm/current-table-percent Cell width.
- [x] Qualify private preflight, empty no-op, Cancel, single Undo and repeated-width loading.
- [x] Record source/installed/native/PDF evidence and adjacent source designs.
- [x] Native cell wrap/fit and table-default-margin inheritance (2026-12-07).
- [ ] Independent row-specific widths and exact Word fit/autofit reference equivalence.
- [ ] Oversized atomic child-band recursion, rotated outer continuation and physical/DPI stress.

Final source and installed host **33/33** each, layout/PDF **38/38**, installed
viewport **9/9**, installed core **1/1**, plus an inspected owned UI capture run.
See QUALITY.md for exact logs and limits. SDK is 0.18.5, writer API stays 0.1.13;
no source-model or checkpoint change. Broad 1.2/1.3 remain open for the listed options.


<a id="stage4-cell-wrapfit-and-table-default-margins-2026-12-07"></a>

### Cell wrap/fit and table-default margins (2026-12-07)

- [x] Add canonical CellOptions and live owning-table padding defaults.
- [x] Resolve defaults in sizing, flow, continuation, validation and private controls.
- [x] Preserve source/font height while deriving fitted inline geometry; retain LF.
- [x] Add native mixed-state subdialogs, explicit side masks, outer Cancel/single Undo.
- [x] Persist new distinctions conditionally in v21; retain older encodings where possible.
- [x] Rebuild SDK 0.19.0 / writer 0.1.14 static consumers and record qualification.
- [ ] Qualify exact Word spacing/autofit and complete DOCX mapping independently.

Final source and installed host **33/33** each, layout/PDF **40/40**, installed
native viewport **9/9** and installed core **1/1**. See QUALITY.md for artifact
paths and clip/native-fit limits. The former no-wrap/fit/default-margin gaps are
closed for this native profile; independent row-specific widths and broader
professional flow / physical-input gates remain open.


<a id="stage4-source-backed-architecture-and-word-policy-report-2026-12-07"></a>

### Source-backed architecture and Word policy report (2026-12-07)

- [x] Add dated graphical component/document/edit-flow assessment and compatibility matrix.
- [x] Capture eight final Word cell-option probes with source/hash preservation.
- [x] Correct short-fit expansion through cluster spacing in SDK 0.19.1.
- [x] Retain an offline regression that explicitly names the fixed-width noWrap gap.
- [x] Keep renderer-only targets optional and qualify a fresh layout-only profile.
- [ ] Complete general DOCX exchange, exact Word metrics/autofit, incremental book
  pagination and public interactive embedding hooks.

Source and installed host **33/33** each, layout/PDF/reference **42/42**, final
viewport **9/9**, core **1/1**, renderer-free layout **2/2**. The report and QUALITY.md
also retain an initially transient viewport assertion and the stronger test's
limits; its original cause is not claimed to be proven.


### D2 preservation and file safety delivered (2026-12-07)

SDK 0.20.2 and Typelior implement the first current-execution-order increment.
No authored value/checkpoint format changes. Writer 0.1.15 corrects its installed
SDK requirement (formerly 0.19.0); the widget API is unchanged. Rebuild consumers
for the added Change notification flag. Remaining percentage-width semantics,
rotated input stability, localization/reporting, settings, missing fonts and
background I/O remain open; the whole D2 package is not complete.


### Modern percentage-width basis delivered (2026-12-07)

SDK 0.20.3 uses one private measurement budget across native layout and DOCX.
The parent text extent is independent of indent and internal cell margins.
Export explicitly selects mode 15. Legacy/default percentage semantics remain
an explicit unsupported import decision, not a second canonical layout model.
Eleven synthetic actual engine DOCX/native PDF inputs have fresh Word 16.0.20625
captures and an offline source-hashed baseline. Small border-width/origin deltas
remain explicit. No authored/checkpoint/widget-API format changes. See
[ADR 095](../../fltk-writer/docs/adr/095-modern-percentage-table-profile.md) and
[QUALITY](QUALITY.md) for evidence and remaining limits; broad TABLE/D2 gates stay open.


### Rotated navigation correction delivered (2026-12-07)

- [x] Reproduce the old offset-1/null-layout failure with deliberately stale,
  test-owned printable input: an incomplete simulated arrow authored a revision.
- [x] Supply complete non-text events and restore all FLTK globals; require source
  identity and null-safe failure diagnostics in the original smoke path.
- [x] Correct the separate retained physical-goal defect on explicit selection,
  including switching rotation direction, in writer 0.1.16.
- [x] Qualify installed two-window rotation/reverse/Shift/zoom navigation with
  controlled stale text/composition; 30 runs give 12000 cycles / 48000 keys.

Source and installed campaign details are in [QUALITY](QUALITY.md). This closes
the recorded synthetic rotated-navigation failure, not every physical keyboard,
IME, monitor-DPI, rotated table-flow or large-document stress gate. SDK 0.20.3,
authored state/checkpoint formats and public API shapes are unchanged. See
[ADR 096](../../fltk-writer/docs/adr/096-explicit-placement-and-synthetic-navigation.md)
for the two causes and why production compose/IME dispatch is unchanged.

### Supplied-document preservation increment (2026-12-07)

- [x] Preserve heading/body outline levels, including absent inheritance versus
  explicit body 9, through canonical styles/Undo, DOCX and conditional recovery v22.
- [x] Require explicit Save As after an approved partial import; do not retain
  the original as the ordinary Save destination. Verify original bytes.
- [x] Distinguish legal unsupported fixed negative margins/sparse rows from
  malformed input; reject unsafe partial representations.
- [x] Bound auto-height rotated text by the cell's usable width; qualify wrapped
  source coverage/hit/PDF inside an intact nested ancestor.
- [x] Add an explicit local campaign over five supplied DOCX/Word-PDF pairs,
  two semantic export/reopen cycles, checkpoint and line-geometry checks. One
  admitted sample has stable native pixels; four remain unsupported, not passed.
- [x] Correct native font popup clicks on an already-preselected/filtered row;
  retain a controlled failing native-mouse regression in fontchooser 0.2.1.
- [ ] Match Word's rotated-cell auto-height/column packing and resulting page
  text distribution; three matching page totals are not layout equivalence.
- [ ] Admit the remaining supplied documents feature by feature without silent
  loss; keep sections/fields/images/conditional styles explicitly reported.

Engine 0.21 grows public paragraph values; writer 0.2 and all consumers rebuild.
[ADR 097](../../fltk-writer/docs/adr/097-docx-outline-and-private-preservation.md)
records module boundaries/reuse. Inputs and private reports remain local and are
not public test fixtures. See QUALITY for actual final test evidence and limits.
This increment does not close broad D2/TABLE:1.2/1.3/2.1 or DOCX D6/D9/D10.

### Mixed document selection correction (SDK 0.22 / writer 0.3)

- [x] Reproduce the original public Select All failure when a table separates
  body paragraphs; retain it as a native regression.
- [x] Add one common-story block scope for table-paragraph-table ranges, recursive
  text/paragraph projection and exact paragraph boundary bytes.
- [x] Route native Ctrl+A to the whole main story, including from cell context;
  permit pointer/Shift range crossing while retaining single-table grid selection.
- [x] Connect themed selection geometry, host formatting targets and atomic
  replacement/Delete to that same engine authority; preserve outside prefix/suffix.
- [x] Qualify final source/installed-widget/native campaigns: source application
  41/41, installed viewport 12/12 and engine/installed core 1/1 each. Exact
  outcomes and changed legacy scope assertions are recorded in QUALITY.
- [ ] Extend richer partial-row/cell boundaries across multiple tables, rich
  clipboard and broad long-document/physical-input qualification.

Selection correction is part of the current editing/DOCX usability gate, not a
new parallel roadmap. It changes no file/recovery schema. See writer ADR 098.

## Rendering correction: fractional-DPI cell ink (2026-12-08)

- [x] Reproduce missing cell-text bottom strokes with an owned mixed 11/13 pt
  table, a baseline at a tile boundary and real Windows screen capture.
- [x] Keep document tile image caches at their existing physical pixel sizes;
  compensate Windows GDI placement rounding in the raster origin/LRU key.
- [x] Add an untiled-raster ink comparison, since partial/full widget redraw
  comparisons repeat the same tile defect.

This writer 0.3.1 presentation correction leaves engine/file formats unchanged.
Qualification and limitations are recorded in QUALITY.md. It does not close the
remaining DOCX D2 or broad physical-device/DPI/table-parity work.

## DOCX D2: resolved rotated peer frames (2026-12-08)

SDK 0.22.1 corrects the frame used by rotated paragraphs after other cell content
has enlarged their row. Several paragraphs share one frame, clockwise text starts
at its right edge, and AutoFit consumes those same columns. The model, authoring
properties, history and file/checkpoint schemas remain unchanged. Actual Word
controls cover seven owned production-DOCX cases; the offline oracle retains
column text/breaks and explicitly records metric differences.

Standalone all-rotated auto rows, Word exact/minimum row-margin interpretation,
rotated center/bottom/mixed nested stories and remaining supplied-file feature
blockers stay open. This is a scoped D2 improvement, not seven fully Word-compatible
documents. See QUALITY.md for native/source/installed/private-input evidence.

## Color-picker usability correction (2026-12-08)

- [x] Clear stale rectangular swatch hover outlines through local repaint.
- [x] Retain ordinary outside-click cancellation and also dismiss after native
  mouse-capture loss, preserving the selected color and callback count.
- [x] Translate current palette/contrast/editor labels, help and validation to NL.
- [x] Add source/installed pixel and native dismissal regressions, plus actual
  Dutch text/highlight popup and outside-cancel checks in application smoke.

The reusable behavior belongs to fltk-colorchooser 0.1.2; Typelior owns its Dutch
catalog. Engine, DOCX and recovery data are unchanged. See QUALITY.md for evidence.

## Color-picker routed hover follow-up (2026-12-08)

The 0.1.2 hover check was incomplete: direct ENTER/LEAVE bypassed FLTK's grabbed
menu dispatch, and did not exercise overlapping hexagons. This supersedes its
claim to have resolved the reported multiple hover borders.

- [x] Resolve one hover target by coordinates during grabbed movement, including
  gaps, transitions to More colors and outside points, independently of selection.
- [x] Restore damaged hex backgrounds and neighboring polygons together through
  bounded parent damage; retain normal standalone and modal ownership.
- [x] Fail all three routed hover tests with original production code, then
  restore exact pixels after all 70 text, 138 standard and 15 highlight visits.
- [x] Qualify source and installed component 0.1.3; relink the Typelior preview.

Engine/writer, file formats and authored state are unchanged. See QUALITY.md.

## DOCX D2: compact auto rows and expanded supplied corpus (2026-12-08)

SDK 0.22.2 tries a compact one-line-height span for direct top-aligned automatic
rotated cells in one row. The fit is accepted only without layout issues;
otherwise prior bounded intrinsic measurement remains. Larger peers still resolve
the final frame. Minimum/exact rows, vertical spans and rotated stories owning
nested tables retain their policy. An owned, source-hashed Word input now produces
the same five short columns; full borders/metrics and clipped long-row parity stay
open. No file feature, authored property or recovery schema was added.

The supplied local folder now contains **eight DOCX files**, six adjacent PDFs
and two inputs without PDFs. Current strict two-cycle import/export/recovery/
geometry checks retain **one admitted, seven unsupported, zero unexpected errors**.
The larger book PDF has 309 pages; that is source-document coverage metadata, not
a passed engine benchmark. All private files remain read-only and untracked.
An older adjacent PDF is not assumed to match a resaved input.

The existing navigation fixture's hardcoded LF offset was replaced with actual
visible-column bounds. Installed two-window/zoom checks cover compact and explicit
minimum-height profiles, both rotations and Shift. This does not close full Word
auto-height, broad physical-input/DPI or the remaining real-document blockers.
See QUALITY.md for qualified results and retained original failures.

### Formatting diagnostics and signed paragraph outdents (2026-12-08)

- [x] Screen-only nonprinting marks through the reusable writer 0.4.0 paged-view
  API: spaces/NBSP, tabs, LF, paragraph and terminal cell ends, including empty
  paragraphs and nested/rotated examples. Home pilcrow/View/Ctrl+Shift+8 and a
  host preference synchronize current/new shared windows without document edits.
- [x] Turjan 0.22.3 signed physical left/right paragraph indents: strict DOCX
  direct/style import/export, checkpoint/history, native centimeter editing,
  relative indentation and canonical margin hit/layout regression.
- [x] Readable Dutch labels for the reported spacing, inline/column, ligature,
  numbering and header/footer diagnostics, preserving codes/counts/unknowns.
- [ ] Complete the broader readable-report gate for all importer diagnostics.
- [ ] Contextual spacing, hyperlink targets, notes, headers/footers, numbering
  and OpenType ligature semantics remain in their existing feature packages.
- [ ] Hidden-text revealing, section/page-break diagnostic banners and full bidi
  marker parity remain open. Screen-only marks do not complete authored paragraph-
  mark formatting or advanced typing geometry.

Evidence and the unchanged strict private-corpus boundary are in QUALITY.md.


### Contextual paragraph spacing delivered (2026-12-09)

- [x] Canonical bool and optional definition property, inherited true, explicit
  false, mixed/direct style commands, ordinary history and conditional recovery v23.
- [x] One story-local effective gap for body, table measurement, rotated text,
  AutoFit, keep reservations and row fragments. Same named identity survives
  direct appearance changes; different derived styles and nested table/story
  boundaries do not become equal-style adjacency.
- [x] Strict DOCX empty/true/0 mapping, document defaults and inherited false
  override. Ordinary export bytes retain the existing source-hashed Word oracles.
- [x] Shared Paragraph spacing-tab checkbox and Dutch label, private preview/Cancel,
  native accepted true/false and Undo. Existing reusable controls are sufficient.
- [x] One/both-sided residual geometry, cell/rotation/auto height, split rows,
  nesting boundaries, keep lookahead, strict semantic reopen and embedded-font PDF.
- [ ] Legacy allowSpaceOfSameStyleInTable reversal, general Word noncontextual
  spacing/auto-spacing compatibility, mirrored indents and advanced outline/tab UI.
- [ ] Investigate an intermittent native Open/Redo assertion if it recurs; retain
  synthetic source/history diagnostics and serial repetition evidence in QUALITY.

This completes one formatting/DOCX slice, not broad D2 or full Word parity.
Multiple page text columns, hyperlinks, lists, fields, notes and headers remain in
D3-D10. The next real-input correctness work includes sparse/omitted table grid
rows and conditional table styles; keep semantic hyperlink work in its existing
position after the active correctness gate. See ADR 099 and QUALITY for evidence.

## Optional ligatures delivered (2026-12-09)

- [x] Four independent optional features, explicit none/inherit, canonical edits,
  native Font/Advanced choices, NL labels, Undo and conditional recovery v26.
- [x] Exact Word 2010 namespace mapping of all 16 values, strict roundtrip and
  explicit malformed/unsupported/reset handling; legacy package bytes retained.
- [x] Reused HarfBuzz policy, absent-feature fallback, tracking suppression and
  retained wrapping/caret/hit/selection/PDF, tested through a renamed GSUB fixture.
- [ ] Endnote anchor/body and default-header text/pictures remain the next target
  blockers; strict complete-document acceptance and actual Word/PDF parity stay open.

Engine 0.26 / writer 0.8 require rebuilt static consumers. See ADR 102 and QUALITY.
The read-only actual-target check preserves standardContextual and removes its
ligature diagnostic; an explicitly partial saved copy is not complete admission.


## Endnote ownership prerequisite delivered (2026-12-09)

- [x] SDK 0.27 distinct endnote object/story kinds; legacy enum values retained.
- [x] Existing collapsed reference maps, canonical Edit text, ownership deletion,
  live ranges and Undo; footnotes/endnotes cannot own the wrong story role.
- [x] Conditional recovery v27, malformed/downgraded payload rejection and exact
  v1 legacy-footnote control. Installed writer 0.9/viewport consumers qualified.
- [ ] Source-addressable atomic reference slots, appearance/numbering policy,
  actual note flow, TextEditor/native contexts and DOCX parts remain D8 work.

The first source run was 44/45 because the new fixture assumed TextEditor note
selection was already enabled. The corrected ownership-scope probe passes and
explicitly guards that pending interface. See ADR 103 and QUALITY for full evidence;
no full 45/45 rerun or actual-document note admission is implied.


## Atomic note references delivered (2026-12-09)

- [x] SDK 0.28 managed U+FFFC source slots with exclusive after-affinity anchors;
  distinct caret sides, selection, Backspace/Delete and source replacement.
- [x] Shared ownership deletion/Undo, nested table and mixed Ctrl+A cleanup,
  literal-copy distinction, Unicode-adjacent boundaries and conditional recovery v28.
- [x] Full source 46/46, installed boundary 1/1, viewport 14/14, DOCX 4/4,
  writer 2/2 and standalone core 1/1. Evidence/initial selection-path failure are
  retained in QUALITY. Static consumers now match writer 0.10 / SDK 0.28.
- [ ] Numbering/appearance policy, generated reference geometry, note flow and
  native note-body contexts remain D8's next gates. Rich note clipboard and strict
  DOCX note mapping are not implied by raw UTF-8 copy or canonical source editing.

This completes the source/edit prerequisite; note rendering still explicitly rejects
unsupported flow. No real-document note or fresh Word/PDF parity claim is added.


## Note numbering and reference policy delivered (2026-12-09)

- [x] SDK 0.29 core NoteSettings and installed notes.h: independent source-order
  decimal/lower-Roman/upper-Roman labels, positive starts, placement intent and
  explicit single-section/page-context restart policy. No typed numeral prefixes.
- [x] New superscript references through ordinary source spans; surrounding prose
  and mixed Ctrl+A replacement retain ordinary typing appearance. Explicit typing
  attributes still win; recovered old reference styles are not migrated.
- [x] Effective DOCX settings and one-section overrides, strict value/namespace/
  duplicate probes and independent ZIP/XML checks. Word defaults and footnote
  sectEnd normalization are explicit. Actual note parts remain unadmitted.
- [x] Conditional checkpoint v29, unchanged default profiles and SQLite schema;
  policy no-op/Undo, deletion renumbering and immutable-reader controls.
- [x] Writer 0.11 / SDK 0.29 package boundaries, adjacent designs and ADR 105.
- [ ] Next: shared generated reference geometry and note-body flow, followed by
  native note contexts and strict note-part import/export. Body-marker formatting,
  separators, custom formats, rich clipboard and multi-section flow remain open.

QUALITY records the focused regression failure/correction and exact campaigns,
including any native timing failures/retries. No new private-document admission,
physical note pagination or Word/PDF parity is implied by settings support.

Dependency deliveries: engine **b358d56 (0.29.0)**, writer **66ac1b0 (0.11.0)**.


## Shared managed endnote geometry delivered (2026-12-10)

- [x] SDK 0.30 reuses source-order labels, original body/note paragraphs, canonical
  story spacing, HarfBuzz shaping and ordinary paragraph/table pagination. References
  keep their U+FFFC source extent and two caret sides; numbers never become typed
  source text. Prefixes and default separator rules have derived geometry only.
- [x] Shared retained raster/PDF output, long-note continuation pages, keep-lines,
  empty notes, nested/rotated/repeated-header cell references and word attachment.
- [x] Writer 0.12 note text contexts, local keyboard/pointer selection, replaceable
  context callbacks, independent two-window selections and source ownership Undo.
- [ ] Next target-specific file gate: map actual DOCX note parts/references/body
  markers/separators with strict export/reopen and independent XML qualification.
  The supplied evaluation document's endnote is not yet admitted by the importer.
- [ ] Footnote page-bottom/beneath-text reservation remains a separate layout step;
  page counters, full bidi/hidden/legacy profiles, custom separators, note tables,
  insertion/return controls and rich clipboard remain open.

This increment adds no authored field or recovery format. Conditional v27-v29
already retain source ownership, inline references and policy. QUALITY records
exact synthetic/installed/native campaigns and their limits; no Word comparison or
new private-corpus preservation score is implied by renderer consistency.

Dependency deliveries: engine **51bc86b (0.30.0)**, writer **b4958b3 (0.12.0)**.

## Shared managed footnotes delivered (2026-12-10)

- [x] SDK 0.31 reuses managed source references, labels and paragraph glyphs for
  page-bottom/beneath-text footer reservation and ordered original-story continuation.
- [x] Feasible short notes follow references. Main-text keep groups, whole-table
  and header/first-data reservations include footer costs. Repeated headers do not
  clone notes. Impossible co-located starts may defer later notes in source order.
- [x] Writer 0.13 shares local note selection/navigation, independent two-view
  typing/history and replaceable context callbacks with the existing endnote path.
- [x] Complete source 47/47, installed layout/PDF 58/58, viewport 16/16, DOCX 4/4,
  writer 2/2 and standalone core 1/1. QUALITY retains exact logs, timings, initial
  keep failure and corrected independent PDF oracle. Adjacent designs and ADR 107
  document ownership/flow. Recovery remains conditional v27-v29, with no new schema.
- [ ] Next: map actual DOCX footnote/endnote parts together, including references,
  marker formatting and separators, then strict export/reopen/independent XML.
  The local evaluation document's endnote is still not admitted by the importer.
- [ ] Reference-bearing table-band continuation (currently intact; oversized bands
  reject), explicit footnote page breaks, page counters, broader bidi/hidden/legacy/
  secondary references, note tables, rich clipboard and insertion/return UI.

Long footer carry drains before table or endnote continuation. This bounded policy
is not a new Word fidelity/performance claim. No new private-input preservation
score was produced. All 128 tests pass; the actual DOCX note file gate stays open.

Dependency deliveries: engine **18a868f (0.31.0)**, writer **065cf72 (0.13.0)**.

## Managed DOCX footnotes/endnotes delivered (2026-12-10)

- [x] SDK 0.32 maps used related footnote/endnote paragraph parts, real reference
  atoms, package-local IDs and own-marker runs through canonical ownership.
- [x] Resolved NoteMarker appearance/gap, atomic marker edits/no-op/Undo and
  conditional recovery v30. Standard rule templates and matching settings selectors
  roundtrip. Note-local links/bookmarks use their own relationship/ID scope.
- [x] Strict two-cycle independent OPC/XML qualification, malformed target/ID/
  namespace/selector/boolean controls and explicit custom-profile loss reports.
- [x] Contextual Go to note / Return to note reference, marker-only font resources
  and real imported-DOCX two-window input/history probes for both kinds.
- [x] Local actual-target note-only diagnostic: all 2932 main/38 note characters
  retained through two strict cycles, v30 recovery, two rendered pages, zero layout
  issues and exact reopen line geometry/independent pixels. Both pages inspected.
  Only a header reference was removed in an ignored owned derivative; the original
  is unchanged and still rejects its header. No full-original or Word parity claim.
- [x] Subsequent actual-target gate delivered by SDK 0.33: inline image layout,
  owned header placement/editing and strict header/media DOCX preservation. The
  untouched original and edited complete copies now pass two-cycle acceptance.
  The actual Word-reference PDF comparison remains open in the target checklist.
- [ ] Custom rules/marks, note tables, rich clipboard, insertion controls and broader
  note numbering/layout profiles remain D8 work. Existing independent gates stand.

QUALITY records full campaigns, focused reruns and the corrected obsolete negative
DOCX assertion. This closes the managed standard-note file increment, not all D8
profiles or the header/image target. No new runtime dependency or SQLite schema.

Final source qualification: **47/47**, with the corrected former negative note
assertion and marker-only invalid-UTF-8 controls. Installed layout/PDF **58/58**,
viewport **16/16**, DOCX **5/5**, writer **2/2** and core **1/1**, with affected
final consumers rechecked as recorded in QUALITY. All 129 current contracts pass.

Dependency deliveries: engine **981e7d8 (0.32.0)**, writer **fcce179 (0.14.0)**.

## Host note-formatting context corrected (2026-12-10)

- [x] Correct Typelior paragraph_targets admission for footnote/endnote stories.
  The former body/cell-only guard rejected ribbon/status queries when entering a
  rendered note, despite the standalone writer accepting its text input.
- [x] Reproduce the reported Unsupported formatting story error in both the
  headless formatting policy and real Application DOCX workflow before the fix.
- [x] Real imported-note selection callbacks, ribbon state, native Ctrl+A, bold/
  alignment, typing, Enter/Undo and Save As/reopen now cover both kinds. Main text
  and formatting remain unchanged; local/cross-note range contracts are preserved.

This corrects the missing host integration from the preceding D8 delivery. Existing
widget/engine evidence did not by itself qualify the application's ribbon path.
No engine/API, dependency, persistence format or note layout profile changes.

Final source application/model qualification: **47/47**, including the imported
note keyboard/ribbon/Open/Save regression (QUALITY retains the failing reproduction).


### Default-header/inline-image complete-target delivery (2026-12-10)

SDK 0.33 / writer 0.15 add one independently editable repeating header, owned image
atoms, immutable RGBA pixels and metadata, LodePNG PNG decode/encode and JPEG-only
stb_image decode, real DrawingML and part-local header/image relationships. The
observed PNG/JPEG naming mismatch is informational; export is lossless from decoded
pixels. Center/right header-style tab policy is canonical and survives inheritance,
DOCX and conditional recovery v31. Full first/even/multiple-section variants,
arbitrary image crops/rotations/effects and general Word parity remain separate.

The original now imports strictly with 43 owned paragraphs and no unsupported issue.
Two independent XML inspections confirm all 40/2932 body, 2/82 header and 1/38 normal
endnote text through two strict saves. Exported pixels match on repeated saves;
source PNG pixels match exactly and the initial JPEG decoding differs from Pillow's
independent decoder by at most 2/255 per RGB channel, alpha unchanged. The source
file is never written. Standalone header/image recovery/layout contracts, independent OPC tests,
two-window native input and actual host/ribbon workflows pass. Both complete routes
(original and atomically edited body/header/note/image) survive v31 and two strict
reopens with exact geometry and independent 100-DPI Poppler pixel equality. Both
pages contain two embedded pictures; visual inspection finds no clipping/overlap.
The last job-local image index optimization retains identical recovery, DOCX and
geometry bytes. Broad suite counts/timings and installed-consumer evidence are in
QUALITY. Private details/artifacts remain only in ignored build output. No actual
Word PDF is supplied, so that comparison stays unchecked; full generic Word
features are not inferred from this concrete-document acceptance.


Dependency delivery for the complete default-header/image gate: engine **a5eb0bc (0.33.0)** and writer **294bdeb (0.15.0)**. Both are committed/pushed before the Typelior consumer delivery. No original private input, media, PDF or recovery artifact is checked in.


Dependency delivery for the bounded memo gate: engine **c9e79a7 (0.34.0)**
and writer **fae2754 (0.16.0)**. Private input and generated comparison artifacts
remain outside version control.
