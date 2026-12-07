# Interim architecture and Word compatibility report

Snapshot: 7 December 2026. Turjan++ SDK 0.19.1, fltk-writer 0.1.14, Typelior development preview.

The component boundaries are a useful foundation for a native word processor.
The current software is still a development editor, not a generally compatible
Word replacement. Editing capability, layout agreement and DOCX interoperability
are different acceptance gates; none should be expressed as a single percentage.

![Current architecture](assets/architecture-2026-12-07.png)

[Editable SVG diagram](assets/architecture-2026-12-07.svg).

## 1. Components and responsibilities

| Component | Current responsibility | Boundary |
| --- | --- | --- |
| **Typelior** | Application commands, ribbon/dialog composition, translation/themes, OS font discovery, window lifecycle, recovery | Application policy stays here; no independent document layout in controls |
| **fltk-writer** | Native editing/input adapter, local selection, scroll/zoom, bounded raster tiles, caret/selection overlays | Consumes the engine; does not own another text/layout representation |
| **Turjan++ core** | Canonical UTF-8, stable IDs, stories/blocks, tables/cells, style definitions/direct overrides, edits, live ranges, immutable snapshots, Undo/Redo | Headless C++ API; no FLTK, SQL, app paths or clinical domain |
| **Turjan++ shaping/layout** | Explicit font bindings, glyph clusters, bidi, line/page/table geometry, caret and selection positions, cancellable layout sessions | Fonts are explicit resources; no dependence on ribbon/window dimensions for physical layout |
| **Turjan++ renderer** | Common Cairo/FreeType paint for screen tiles and searchable embedded-font PDF | Uses retained geometry; does not independently wrap text or paginate |
| **Reusable FLTK libraries** | Ribbon, docking, cells, toolbar/SVG, CSS themes, font/color choosers and generic utilities | Controls and presentation remain independent of document semantics |
| **Host recovery** | Explicit checkpoint codec, versioning, background SQLite publication and retained history | Storage lifecycle is Typelior policy, not an engine dependency |

Current shipping targets use C++/C. No OpenDoc/WordCraft Rust engine or Scheme
runtime is linked into this implementation. Scheme, AI providers and a Word-like
scripting interface remain planned clients of the canonical command boundary.

## 2. Document structure

```mermaid
flowchart TD
  D[Document: owner-thread authority] --> S[Immutable DocumentState revision]
  S --> Stories[Stories own ordered blocks]
  Stories --> P[Paragraph IDs: UTF-8 text and sparse character spans]
  Stories --> T[Tables: shared column grid, unique cell owners and spans]
  T --> C[Cell stories: paragraphs and nested tables]
  C --> T
  S --> Styles[Style definitions, inheritance and direct overrides]
  S --> Resources[Bookmarks, field definitions, anchored objects and owned images]
```

A paragraph LF is a soft line break; paragraph boundaries are structural. Positions
use UTF-8 byte offsets with grapheme-aware editing/shaping, not arbitrary byte
movement. A merged cell has one owner; covered grid positions do not duplicate
its text. Column/cell width edits currently operate on a shared grid. Independent
row-specific cell-width preferences and full OOXML table normalization remain open.

Bookmarks, fields, image resources, frame/note structures are model foundations.
Their presence in a snapshot is not evidence that all inline/floating image,
text-box, field, footnote or page-number workflows are already laid out and editable.
Undo history is also not author-attributed reviewing/tracked changes.

## 3. One edit, end to end

```mermaid
flowchart LR
  I[Native input or accepted host dialog] --> E[Validated Document edit]
  E --> S[New immutable revision and mapped ranges]
  S --> L[LayoutSession worker]
  L --> G[Current-revision lines, cells, pages and carets]
  G --> V[fltk-writer tiles and local overlays]
  G --> P[PDF renderer]
  S --> R[Host recovery worker]
  R --> DB[Versioned SQLite checkpoints]
```

Only the owner/GUI thread edits the document and touches FLTK. Workers retain
immutable snapshots/fonts. Layout cancels/coalesces obsolete jobs and rejects stale
publication by revision/resource generation. Recovery writes complete retained
checkpoints and never edits the live document. Views have independent transient
selection/scroll but share source/history; New window creates another view of the
same document, not a complete multi-document file workspace.

Property subdialogs edit private drafts. Outer OK preflights a candidate and
commits one expected-revision edit; Cancel discards it. Some preview/preflight
layout is synchronous on the GUI thread. This is safe against partial mutation,
but remains a responsiveness concern for large documents.

## 4. Architecture assessment

**Strong boundaries already exercised:** independently installed headless SDK and
widget consumers, one canonical source model, one geometry/render pipeline,
versioned source persistence, source-ID preserving table edits and shared-view
history. Paragraph/font/image resources can be retained across immutable snapshots.
Source identity and physical row fragments are separated, so pagination does not
create editable copies of continued cell text or repeated headers.

**Important remaining engineering work:**

- **Incremental layout.** Visible tile invalidation is local, but the worker still
  runs full document flow. This is not persistent incremental pagination or a
  proven low-latency book editor. Candidate shaping and copied topology/state
  collections also need representative measurement before optimization claims.
- **Application coordination.** main.cpp still coordinates substantial command,
  ribbon/status and lifecycle logic. Existing property modules help; further
  extraction should follow concrete shared responsibilities rather than introduce
  a speculative command framework.
- **Embedding API.** The current paged widget exposes replacement table context
  menus. Generic interactive host markings, arbitrary custom painting and complete
  replaceable text-context menus are not yet a qualified public paged-view API.
  Internal caret/selection overlays do not fulfill that Anathrion integration gate.
- **Interoperability and review.** A production DOCX adapter with unsupported-content
  preservation/loss reporting, reviewing semantics and complete object layout
  still need explicit contracts and fixtures.
- **Qualification.** Current evidence is primarily Windows, synthetic/native injected
  input and bounded cases. Full OS IME/clipboard, accessibility, physical DPI,
  sustained multiple OS windows, large books and non-Windows targets remain open.

During this review one initial blank-continuation viewport assertion failed.
Three diagnostic and three timer-observing reruns passed. The strengthened final
viewport suite passes 9/9, but the original transient cause is not established;
this remains a qualification observation, not a proven production fix.

The measured 1024-cell/four-page benchmark is useful diagnostic evidence. It is
not a 300-page interactive p95, a long-duration memory result or a comparison with
Word on the same hardware/fonts/document. Aggregate test durations are not latency
SLAs.

## 5. What Word compatibility means today

| Area | Implemented/tested here | Word/interchange conclusion |
| --- | --- | --- |
| Text and character formatting | UTF-8, character/paragraph formatting, named styles, effects and explicit fonts | Useful native profile; arbitrary Word styles/languages/OpenType combinations are not certified |
| Tables | Nested ownership, selection, merge/refinement, band edits, table split/join, resizing, row/cell properties, headers, borders/shading and styles | Broad native foundation; selected Word behaviors observed, not all table normalization/flow |
| Pagination | Keep/widow rules, repeated headers, long-row fragments, connected vertical spans and per-fragment alignment | Bounded comparisons; oversized recursive child bands, rotated outer continuation and floating flow remain open |
| Cell wrap/fit/margins | Native policy, live table defaults, explicit opt-out, source/history/recovery | Eight new Word probes clarify matches and a fixed-width noWrap difference below |
| PDF | Common geometry, embedded-font searchable PDF at SDK level | Engine export is tested; this is not complete publishing UI or a Word pixel-equivalence certificate |
| Images/text boxes/fields | Owned resource/model foundations | Full native layout/editing/clipboard and Word-like field/review workflows remain incomplete |
| **DOCX files** | Synthetic test generators/capture probes and prototype research | **No general production DOCX reader/writer or arbitrary two-way roundtrip in Typelior** |
| Comments and tracked changes | Range/history primitives and tests | No complete reviewer metadata, comments/replies, accept/reject and Word roundtrip |
| Scheme and AI | Canonical edit/proposal validation foundations | Runtime/provider/object binding and finished co-writing UI remain planned |

The synthetic DOCX generators are reference instrumentation. They are not the
application's save/import implementation. Likewise, importing an engine checkpoint
is different from opening a Word document. Matching a document constructed directly
in the native model does not exercise a DOCX importer that does not yet exist.

## 6. Evidence from Word

Reviewed observations identify **Word 16.0.20625** and exact input/output hashes.
Existing baselines cover specific paragraphs, merged-table structure, split/join,
keep/widow page allocation and four center/bottom alignment cases. The new eight
cell-option captures preserve source text in Word-resaved copies. Their exact
requested font is recorded, but matching family names does not certify identical
font binaries, rasterization, baseline metrics or universal page breaks.

The new fixed-width table probes found:

| Probe | Word observation | Current native status |
| --- | --- | --- |
| Ordinary long text | Five physical lines | Same line count for this input |
| Long fitted text | One compressed line | Same qualitative compression policy; exact glyph positions differ |
| Short fitted text | Natural glyph widths with increased letter spacing | Corrected in SDK 0.19.1; previously the native editor stretched glyph outlines |
| Fitted text plus explicit LF | Separate fitted source lines | Same two-line policy; explicit LF retained |
| Explicit versus table-default margins | Explicit cell padding overrides the owning table defaults | Same relative ownership/override policy; exact coordinates are not identical |
| Fixed-width noWrap | Word still wraps the probe into five lines | **Known difference:** native no-wrap remains one clipped unbroken line |

![Short-fit reference comparison](assets/cell-fit-comparison-2026-12-07.png)

The offline regression checks supported policy matches and explicitly reports that
known noWrap difference. A green test that records a known difference must not be
presented as proof of parity. Short-fit expansion now uses spacing between complete
visual shaping clusters without splitting combining groups; compression retains a
derived outline factor. Single-cluster/tab expansion and exact Word rounding remain
outside this specific observation profile.

Word automation opens only named synthetic read-only inputs in a new bounded
instance, refuses existing Word sessions, disables macros and never modifies user
documents. Word is optional reference equipment; normal builds and offline baseline
checks do not require Microsoft software or a paid document engine.

## 7. Recommended delivery order

1. Keep the new reference gates and explicit mismatch list; extend to interacting
   nested/floating tables and row-specific grid widths as those features arrive.
2. Finish the current flow gaps with source conservation, hit/selection, history,
   persistence and independent PDF checks together.
3. Deliver a declared initial DOCX import/export profile with preservation/loss
   reporting. This is the major gate for useful document exchange with Word.
4. Measure representative long documents, then introduce reusable shaping/layout/
   pagination caches while checking incremental output against complete layout.
5. Qualify public host annotation/context/drawing APIs before claiming Anathrion
   integration; add Scheme/AI/review through the same validated edit boundary.

A new engine rewrite or changing GUI framework is not justified by this audit.
The main gaps are unfinished capabilities, interoperability and qualification.
This conclusion is an engineering assessment of the current code, not a claim
that today's engine is already Word-equivalent.

## 8. Source and evidence map

- [Canonical model API](../../../turjan-docengine/include/turjan/document.h),
  [table/cell structure](../../../turjan-docengine/include/turjan/structure.h),
  [layout worker](../../../turjan-docengine/src/layout_session.cpp).
- [Paged widget public API](../../fltk-writer/include/fltk_writer/paged_view.h),
  [host commands/lifecycle](../src/main.cpp), [property workflow](../src/table_properties.cpp.design.md).
- [Recovery codec](../src/checkpoint_codec.cpp.design.md), [qualification](QUALITY.md),
  [table plan](ROADMAP.md#tables-table-editing-plan), [shared roadmap](ROADMAP.md#shared-implementation-roadmap--three-levels).
- [New Word observations](../tests/reference/baselines/word-cell-options-16.0.20625.json),
  [offline verifier](../tests/reference/verify-cell-options.py),
  [native counterparts](../tests/layout/cell_options_reference.cpp).

Current campaigns: source and installed host 33/33 each, layout/PDF/reference
42/42, final viewport 9/9, installed core 1/1 and fresh renderer-free layout profile
2/2. Final campaign logs, timing limits and inspected comparison artifacts are
recorded in QUALITY.md.

## Follow-up: recursive nested rows (SDK 0.19.2)

The later same-day increment closes oversized opted-in nested-band fragmentation through the existing row/span planner, including child/parent vertical spans. Public model/widget/checkpoint contracts are unchanged. Natural nested units are retained privately; the same flat geometry still drives screen, hit testing and PDF. Conservative packing and native all-level header repetition differ from Word in the new source-hashed observations. See the table plan and QUALITY.md for final evidence. Rotated/floating flow, full DOCX exchange and production physical stress remain open.

Final nested-row qualification: source and installed host **33/33** each,
layout/PDF/reference **45/45**, installed native viewport **10/10**, installed
core **1/1**, engine contracts **1/1**, renderer-free layout **2/2**. Engine
f5d5505 and writer ADR b9333ef are pushed. QUALITY.md retains the earlier
intermittent rotated-navigation failure, diagnostic run and final complete logs;
it is not claimed as a resolved production defect.

## Follow-up: DOCX interchange (SDK 0.20)

The later same-day increment adds the optional engine component for strict initial DOCX import/export with coverage reports (writer ADR 093), and Typelior then gained Open/Save As DOCX on top of it ([DOCX chapter](ROADMAP.md#docx-docx-support-plan)). Section 5's statement that no production DOCX reader/writer exists now applies only to arbitrary-document fidelity: fields, numbering, hyperlinks, comments/revisions, headers/footers, images and floating objects are reported as unsupported, and the table/Word gates stand as written. Evidence and limits are in QUALITY.md.
