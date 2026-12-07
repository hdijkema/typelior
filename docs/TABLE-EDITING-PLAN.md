# Table editing plan

Priority updated 2026-12-04: full professional table functionality, delivered in
qualified increments. The earlier ribbon correction is complete. Checkboxes describe delivered behavior; unchecked items remain open.
The existing canonical rectangular/nested table model is the starting point.

Latest increment (2026-12-07): SDK 0.19.2 / writer 0.1.14 supports recursive
oversized opted-in nested-row fragments. Cell wrap/fit, live table defaults and
conditional v21 persistence were delivered earlier the same day. Tall logical
rows, mixed row scopes and shared-grid Cell width were delivered on 2026-12-06.
See the final increment sections for current capability matrices; earlier dated
SDK sections retain their historical scope.

## Execution order towards Word-level table workflows

This is the delivery order, not a claim of existing Word parity. Each milestone
includes engine behavior, the reusable widget API, usable controls, persistence,
Undo/Redo and reference evidence. Detailed capability checkboxes follow below.

| Order | Deliverable | Current status / completion gate |
| --- | --- | --- |
| A | Reliable basic editing | Delivered initial profile: nested tables, selections, insert/delete, column resize/distribution, first property pages, shared themes and context menus. Physical input/DPI qualification remains open. |
| B | Merge and split | **B.1 and B.2 delivered.** Spans/coverage, cell merge/refinement, span-aware bands, table split/join and sustained model/native/nested campaigns. Next: C, row/cell properties. |
| C | Complete table/row/column/cell properties | **Row profile and shared-grid Cell width delivered.** Mixed selected-row rule/height/split, Previous/Next, sizing/margins/alignment/direction, RTL and percent grid widths. Native cell wrap/fit and default-margin inheritance are delivered; independent row-specific widths and exact Word fit/autofit reference equivalence remain open. |
| D | Borders, fill and table styles | **Initial native profile delivered.** Shared-edge borders, thickness/style/color, cell fill/patterns, five presets, header/total/first/last/banded flags and matching screen/PDF output. Native private-draft dialog and shared ribbon SVG. |
| E | Pagination and flow | Root and recursive nested auto/minimum rows, connected spans, repeated headers, per-piece alignment and whole-table keep delivered. Rotated/floating flow, anchors/text wrap, captions and broader Word equivalence remain open. |
| F | Interoperability and production qualification | DOCX roundtrips against Word, semantic PDF/accessibility, keyboard/selection/clipboard, multi-window history, malformed input, long documents and measured performance. Word comparisons begin in B and continue through all milestones. |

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

## 1. Reliable structure and direct manipulation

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
- [x] Drag-resize rows and the whole table; remaining width rules, automatic
  content/window sizing, and equal row/column distribution.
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

## 2. Usable table tools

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

### 2.2 Visual/input qualification

- [ ] Qualify light/dark, localized labels, 100/125/150/200% DPI, narrow screens,
  physical mouse/keyboard/focus and accessibility. Synthetic callbacks are a
  useful regression boundary, not a substitute for these checks.

## 3. Professional pagination and interoperability

### 3.1 Layout and files

- [x] Repeat one or more leading header rows on following pages, preserving one
  editable source and unambiguous caret/hit semantics for repeated visual content.
- [ ] Split rows across pages and combine paragraph flow rules
  with cell/row constraints. Current outer rows stay intact; oversized rows reject.
- [ ] DOCX import/export and reference campaigns against Word for supported table
  cases, including widths, nested/merged cells and page boundaries.

### 3.2 Flow placement and captions

- [ ] Ordinary in-flow tables and floating tables with explicit anchor, position,
  text wrapping, offsets, move-with-text/anchor-lock and stacking semantics.
  Reuse canonical anchor/geometry concepts without cloning table stories.
- [ ] Text flow around floating tables and stable hit/selection/draw order across
  pages; document nested-table placement restrictions and collision behavior.
- [ ] Captions above/below a table with a real sequence/numbering field, caption
  style, bookmark identity and keep-with-table behavior.
- [ ] Update numbering, cross-references and a list of tables after insert/delete,
  moves, Undo/Redo and document import/export; never bake the number into plain text.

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

## Table layout ribbon presentation (2026-12-04)

- [x] Replace text-only groups with shared automatic columns and pinned SVG icons.
- [x] Group selection/properties, directional insertion, scoped deletion,
  merge/split/join and column sizing; provide explicit translated tooltips.
- [x] Use the existing native selection dropdown and shared compact-group handling.
- [ ] Complete the later design/layout actions for row/cell properties, borders,
  shading and headers as their engine milestones become available.

This is presentation of working A/B commands. It does not mark C/D/E engine
capabilities delivered. Source icon provenance and reusable layout ownership are
recorded in ADR 071; no application-specific ribbon CSS is added.

## Word-reference refinement (2026-12-04)

- [x] Follow the supplied layout hierarchy: small Table actions, menu-only Delete,
  prominent upper insertion, three small insertion rows and three Merge rows.
- [x] Draw direction-specific original thin SVGs and retain theme/DPI handling.
- [x] Keep Select/Delete opening non-destructive; retain table Join in the split
  arrow/context and qualify independent primary/menu enabled state.
- [ ] Add Word's remaining row/cell dimensions, nine alignment actions, margins,
  text direction and header/data workflows through their engine milestones.

ADR 072 supersedes the earlier large Select/Properties and large Merge layout.
Unimplemented drawing/gridline/row-height controls are not cosmetic placeholders.

## C.1: Vertical cell alignment (2026-12-04)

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

## C.2: Logical row heights (2026-12-04)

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

## Repeated table headers (2026-12-05)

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

### Planned text-to-table conversion

- [ ] Convert selected paragraphs/text to a table with tabs, commas or a custom
  separator; preview the inferred rows/columns before acceptance. Preserve UTF-8,
  formatting, references and one-step history, including malformed/uneven input.
- [ ] Expose the operation in Insert/Table controls and selection context menus,
  with Cancel, readonly, recovery and installed-consumer qualification.

Status on 2026-12-05: no conversion engine command or UI is implemented yet.

### Next 1.2 flow increments

- [ ] Define and implement split-row fragments and cell paragraph flow constraints,
  including oversized rows and merged/nested restrictions, with one source story.
- [ ] Extend the private Row/Cell pages only for implemented constraints; qualify
  accept/Cancel, mixed values, readonly, stale revision, persistence and history.
- [ ] Continue the separate physical input/DPI/nested/multi-view/performance gate.

Repeating leading headers is a completed increment, not completion of these gates.

### Repeated header delivery evidence

Source/installed host 33/33 each, layout/PDF 25/25, native viewport 5/5 and installed
core 1/1. Focused source/installed smoke plus viewport checks qualify the final
lookahead/caret adjustments. See [QUALITY.md](QUALITY.md#repeated-header-qualification-2026-12-05)
for test paths, exact scope and limits. New tests include complex header contents,
one editable source on three pages, six native edit/Undo cycles and independent
searchable PDF/raster checks. This checks only the specific header item above.

## Remaining scope in 1.2, 1.3, 2.1 and 2.2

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

### Current delivery checkpoint

Whole-table keep, the insertion grid/exact dialog, explicit deletion scopes,
Table layout/design pages, preset/flag controls and shared native SVG menus have
working native/recovery/history evidence. Source/installed host 33/33 each,
layout/PDF 25/25, viewport 5/5; utils 6/6 and installed 3/3; toolbar 2/2 in both
modes; CSS 3/3 plus installed 1/1. See [QUALITY.md](QUALITY.md) for precise final
run paths, visual inspection, compatibility, and remaining input/flow limits.

## Row pagination priority: first bounded profile (2026-12-05)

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

## Cell paragraph link increment (2026-12-05)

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

## Nested row-band continuation (2026-12-06)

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

## Connected vertical-span pages (2026-12-06)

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

## Continued-cell vertical alignment (2026-12-06)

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

## 1.2 / 1.3 / 2.1: tall logical rows and property completion (2026-12-06)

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


## Cell options and live defaults (2026-12-07)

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

## Word policy reference and architecture review (2026-12-07)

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

## Recursive nested-row fragmentation (2026-12-07)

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

## DOCX corpus preparation (2026-12-07)

- [x] Inspect existing reference corpora and actual tests/scorers at pinned revisions.
- [x] Separate schema/relationship, semantic roundtrip, visual Word and editing evidence.
- [x] Record per-source licence/provenance constraints and a small-corpus reuse recommendation.
- [ ] Admit a 30-document smoke manifest with per-file hashes/notices and expected outcomes.
- [ ] Connect production DOCX import/export/reimport and optional external validation.
- [ ] Run the admitted corpus and publish per-feature compatibility results.

See [the corpus review](DOCX-COMPATIBILITY-CORPORA.md). Native layout passes and upstream benchmark rankings are not Typelior DOCX compatibility scores.

## Shared floating-placement foundation and corpus stage 1 (2026-12-07)

- [x] Reuse existing anchored image/text-frame stories, including ordinary table content.
- [x] Add SDK 0.19.3 atomic anchor/geometry edit; preserve identities, pixels and linked flow.
- [x] Qualify invalid/cyclic proposals, no-op, Undo/Redo, installed SDK and unchanged recovery fields.
- [x] Integrate the first three pinned external DOCX fixtures and an integrity/path/expectation guard into optional host CTest.
- [ ] Common floating physical placement/text exclusion, table pagination and native handles/controls.
- [ ] Word anchor/tblpPr import/export and per-feature semantic/visual compatibility scores.

See [the floating-unit plan](FLOATING-OBJECTS-PLAN.md) and [corpus setup](../tests/corpora/README.md). Current layout still explicitly rejects anchored objects; this is a model/test foundation, not completed floating-table UI. Existing in-flow table rendering is unchanged.

## F. DOCX table interchange status (2026-12-07)

Milestone F is no longer empty: the engine reads and writes tables in DOCX
(SDK 0.20.1) and Typelior opens and saves them. The ordered plan for the whole
format is [DOCX-PLAN.md](DOCX-PLAN.md). This section lists what the table profile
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
| Floating tables (`tblpPr`, `tblOverlap`) | reported | n/a | Needs floating placement ([plan](FLOATING-OBJECTS-PLAN.md)) |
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
