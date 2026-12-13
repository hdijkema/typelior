# Reusable editor decision and first extraction (2026-12-13)

[Writer ADR-121](../../fltk-writer/docs/adr/121-reusable-editor-and-environment.md)
assigns the complete reusable editor and document-specific ribbon to writer.
Generic ribbon/CSS/etc. stay in their libraries. Environment adapters supply local
files/HTTP/database and printer services; the engine supplies canonical bytes,
pagination/rendering and history. The optional office object model binds these
actual objects rather than a Typelior-only or duplicated model.

First delivered slice: writer 0.24.1 now owns paragraph target/common-value queries,
format/preset/indent commands and point conversion. Typelior forwards old names
and retains only its font catalog adapter. Dialogs, ribbon and print workflow still
need migration/implementation. The source counts below are the pre-extraction
audit, retained as dated evidence rather than current post-migration totals.

# Current architecture

## Ownership audit (2026-12-13)

The intended boundary is engine -> reusable editor component -> application.
The canonical model, layout, DOCX and history are correctly in turjan-docengine;
fltk-writer correctly owns the native editable canvas, hit testing, selection,
scrolling, painting and table gestures. However, reusable editor UI/controller
work has accumulated in Typelior. This is an ownership gap, not an architectural
goal: embedding a complete editor in Anathrion should not require copying Typelior
Application methods and private dialogs.

### Measured source size

Own tracked C/C++ source/header files, counted as physical nonempty lines,
**including comments**. src/include are production; tests are separate, with
examples/poc grouped as examples/prototypes. Vendored third_party/vendor/external,
generated/build output, documents, PDF/DOCX data and Markdown are excluded.
This is a reproducible source-size measure, not logical SLOC or complexity.

| Repository | Production C++ | Tests | Examples/prototypes | Total C++ |
| --- | ---: | ---: | ---: | ---: |
| turjan-docengine | 14,683 | 584 | 0 | 15,267 |
| fltk-writer | 2,203 | 95 | 141 | 2,439 |
| Typelior | 7,415 | 14,678 | 596 | 22,689 |
| Total | 24,301 | 15,357 | 737 | 40,395 |

Additional own support code in these three repositories: 4,596 nonempty Python
lines and 1,799 CMake lines, largely tests/build integration. These figures exclude
shared FLTK helper repositories, which contain another 8,737 nonempty C++ lines
including their tests/examples; Penthario and unrelated applications are excluded.

### What belongs where

| Responsibility | Current implementation | Intended owner |
| --- | --- | --- |
| Canonical UTF-8 model, edits, styles, history, pagination, DOCX and rendering | turjan-docengine | Engine; keep independent of FLTK/application storage |
| Native editing canvas, caret/selection, scroll/zoom, table pointer interaction | fltk-writer | Reusable writer component |
| Font/paragraph/style/table property dialogs, style preview/pane and default formatting/context UI | Mostly Typelior src | Reusable optional writer editor UI, using existing FLTK libraries |
| Selection-aware formatting queries/actions and default editor command state | Typelior formatting.cpp and parts of Application | Writer editor/controller layer over canonical engine commands |
| OS font-resource catalog and preview provisioning | Typelior FontCatalog | Reusable resource adapter with an explicit host override; assess writer/fontchooser boundary during extraction |
| Generic ribbon/dock/CSS/choosers/cells/popup/window utilities | Dedicated fltk-* libraries | Keep generic libraries; writer supplies document-specific behavior |
| Application windows/documents, preferences, recent paths, file prompts, SQLite recovery and host integration | Typelior | Application |
| Historical checkpoint payload codec | Typelior checkpoint_codec | Keep existing recovery compatibility; do not move it into a widget merely because it serializes canonical state |
| Engine/widget/application integration tests and PDF campaigns | Mainly Typelior tests | Keep host qualification here as explicitly requested; extracted components also need focused library contracts |

The 28 separate editor-related src files selected in this audit contain **3,166**
nonempty C++ lines, plus editor-related portions of main.cpp/application.h. This is
an extraction candidate set, not a claim that every line moves unchanged. It covers
formatting, dialogs, styles/previews, table appearance/properties/toolbar/insertion,
hyperlink/control/list editing and font-resource/chooser support. Application
framing, storage and custom policies must be separated from their reusable parts.

A second concrete issue: the main add_executable(typelior ...) currently lists
13 test/smoke source files unconditionally, containing 2,823 nonempty C++ lines.
This is source inclusion, not a measurement of linked machine-code size. Test
probes should be built into an explicit test host/conditional test target rather
than becoming normal application dependencies. This does not justify moving all
14,678 test lines into fltk-writer: much of that code is correctly host-level proof.

### Intended component shape

```mermaid
flowchart TD
  T[Typelior application] --> U[Optional fltk-writer editor UI and actions]
  A[Anathrion embedding] --> V[fltk-writer editable canvas]
  A -. optional default UI .-> U
  U --> V
  V --> E[Independent turjan-docengine]
  U --> G[Existing ribbon / CSS / chooser / cell / utils libraries]
```

Keep the basic canvas usable without ribbon, docking, SQLite or application
preferences. The optional writer UI should expose concrete dialogs/actions/panels
and accept the active view/document and host presentation hooks. Retain replaceable
context menus, custom drawing/interactive markings and independent views. Avoid a
second document model, universal command framework or application singleton.
No extraction is claimed implemented by this audit. Its order/acceptance lives
only in the shared ROADMAP; earlier architecture reports remain dated evidence.

Earlier source-backed assessment and diagrams: [7 December 2026 report](ARCHITECTURE-STATUS-2026-12-07.md). Earlier sections retain their dated scope.

Historical implementation baseline: 2026-12-03. The ownership audit above is
the current assessment; the following sections retain their earlier scope.

```mermaid
flowchart TD
  T[Typelior: application, ribbon, private dialogs] --> W[fltk-writer: native input and viewport]
  T --> C[Turjan core: UTF-8 state, styles, edits and history]
  W --> C
  C --> S[Immutable snapshots and retained fonts]
  S --> L[Turjan shaping, layout and LayoutSession]
  L --> R[Turjan PageRenderer: screen pixels and PDF]
  W --> L
  W --> R
  T --> P[Host recovery worker and SQLite checkpoints]
  S --> P
  T --> U[Independent FLTK ribbon, dock, cell, chooser and utils libraries]
```

## The authorities

| Layer | Owns | Deliberately outside this layer |
| --- | --- | --- |
| Turjan core | Canonical UTF-8, stable identities, topology, resolved/direct/inherited styles, transactions, immutable snapshots, Undo/Redo | FLTK, dialogs, OS clipboard, SQL, application preferences |
| Turjan optional shaping/layout/renderer | Exact font resources, glyphs, lines/pages, carets, hit/selection geometry and common raster/PDF paint | Ribbon state, host paths and storage policy |
| fltk-writer | Native input adapter, local selection/typing state, scroll/zoom, bounded visible raster tiles and overlays | Typelior/Anathrion workflows, application database, a second text/layout model |
| Typelior | Application commands, ribbon/dialog composition, translation/theme, font discovery policy, UI preferences, recovery lifecycle | Independent glyph measurement or pagination in widgets |
| Standalone FLTK libraries | Domain-free reusable controls and layout/presentation facilities | Document/style semantics and host persistence |

The engine and widgets remain separate repositories/targets. The adapter can be
used by another host without importing Typelior. Anathrion-specific database and
classification behavior does not enter these modules. Scheme/AI should eventually
use the existing canonical command boundary; those integrations are not delivered
by the current paragraph work.

## One paragraph edit, end to end

1. Application::paragraph_dialog queries touched paragraphs, using the existing
   half-open, same-story targeting rules. Mixed values remain absent.
2. edit_paragraph_properties owns a local NamedStyle draft. Native fields hold
   presentation values (cm/points); the reusable OptionalNumber control retains
   explicit zero versus absence and never owns a document.
3. Each preview resolves a private definition into a small synthetic document.
   It uses Turjan layout/PageRenderer. It cannot change the real document/history.
4. Nested Tabs OK changes only that local draft. Paragraph Cancel discards it.
   In style mode, the accepted child remains private until the parent style saves.
5. Validated direct OK routes one layout patch through apply_format and Edit::set_style.
   Turjan publishes one immutable revision and updates live ranges/history.
6. LayoutSession coalesces/cancels obsolete work and publishes only current results.
   fltk-writer paints the shared geometry; the host recovery worker writes a retained
   complete checkpoint. Neither worker edits the live Document or calls FLTK.

LineSpacing is an atomic rule/value property in Turjan, including inheritance and
validation. Widget units/dropdown indexes never become stored model values. The
same line boxes control pagination, tables, selections and PDF. Exact boxes clip
paint, and the viewport includes that clipping policy when comparing cached ink.

## Source ownership after the current cleanup

| Source | Responsibility |
| --- | --- |
| [application.h](../src/application.h) | Private application ownership/method declarations; no SDK API |
| [main.cpp](../src/main.cpp) | Startup, normal lifecycle, ribbon/command wiring, status and recovery coordination |
| [style_properties.cpp](../src/style_properties.cpp) | Font editor, private style resolution and property-page routing |
| [paragraph_properties.cpp](../src/paragraph_properties.cpp) | Paragraph/Tabs editor composition, unit conversion and preview callbacks |
| [property_dialog.h](../src/property_dialog.h) | Concrete private modal/callback helpers shared by Font and Paragraph |
| [application_smoke.cpp](../tests/ui/application_smoke.cpp) | Explicit synthetic UI workflow/probes/captures, removed from main.cpp |
| [application_probe.cpp](../tests/recovery/application_probe.cpp) | Explicit isolated application recovery probe |
| [NativeEvents](../tests/ui/native_events.h) | Test-process input boundary; normal startup installs none |

Application owns its Document/Presentation/window/session/controllers. FLTK parents
own native child widgets; raw child pointers are borrowed. Presentation outlives
the window. The observer disconnects before other owned members die, and destructor
code cancels timers/borrowed dock callbacks before destruction. Fonts/snapshots can
be shared because retained resources are immutable; that is not shared mutable UI.

## Assessment and remaining architecture work

The main engine/widget/host boundary is functional and exercised by source and
installed consumers. There is one text authority and one geometry/render pipeline.
No additional document representation or application-specific engine dependency
was needed for line spacing. Per-source designs and ADRs document the contracts.

There are still limits that matter for a Word-scale application:

- Layout currently performs full document flow and repeated candidate shaping.
  Job cancellation/coalescing and local viewport damage are implemented; paragraph/
  shaping/pagination caches and large-book performance gates are not yet qualified.
- Application still coordinates substantial ribbon/command/status wiring. Smoke
  and recovery fixture implementations are now separate, but the diagnostic CLI
  still links them into the qualified application target.
- Host ParagraphFormat/Patch still combines legacy character/paragraph carriers.
  Commands reject mixed semantic scopes. Prefer the existing canonical patch types
  when the next command API cleanup removes these duplicated forwarding fields.
- Formatting dialogs currently depend on host Presentation/font discovery policy.
  Keep that dependency here until a concrete second host needs a shared dialog API;
  do not move Typelior-specific policy into fltk-writer merely to share a window.
- Full paragraph/table pagination parity, advanced tables/images, production DOCX roundtrip,
  Scheme/AI, physical-input/accessibility and non-Windows qualification remain open.
- Owned image/object/field models already exist; their general inline/floating
  layout and complete Word-style field behavior are not delivered by this profile.
- Undo/recovery history is distinct from full tracked-changes/review behavior.
  Reviewer/authorship, acceptance/rejection and complete comments/merge workflows
  still need their canonical editing and persistence contracts.

This is a sound component foundation, not a claim that the engine is already
equivalent to Word. See the [roadmap](ROADMAP.md#shared-implementation-roadmap--three-levels),
[qualification](QUALITY.md), [engine architecture](../../turjan-docengine/docs/ARCHITECTURE.md)
and [paragraph contract](../../turjan-docengine/docs/PARAGRAPH-FORMATTING.md).

## Formatting UI follow-up

The [formatting sub-plan](ROADMAP.md#formatting-formatting-dialogs-delivery-plan) separates delivered compact native
composition/Dutch chrome from pending pagination/OpenType/Word qualification.
Language is host presentation state; the engine retains language-independent IDs
and canonical authored data. See [translation flow](TRANSLATION.md).

## Paragraph pagination (2026-12-03)

Text flow -> private NamedStyle draft -> ParagraphFormatPatch -> one Document::edit
-> immutable snapshot/history -> Turjan page flow -> shared view/PDF geometry.
Three inherited optional flags preserve mixed/keep versus explicit false. The
host checkpoint codec conditionally emits v9; SQLite remains a host detail and
old v1-v8 documents keep their former byte profile. Static packages rebuild with
Turjan SDK 0.8; installed mode uses fltk-dock 0.3. See
[engine policy](../../turjan-docengine/docs/PARAGRAPH-PAGINATION.md).

## Ribbon presentation and table editing

Ribbon styles now borrow cached canonical StylePreview RGB images rather than
approximating actual definitions with generic FLTK fonts. Application owns image
resources and invalidates by resolved style/caption/tile dimensions/monitor density;
ordinary text edits do not rebuild them. The dock uses the same renderer already.

Table menu/ribbon -> fltk-writer current-cell deletion -> Turjan TextEditor ->
Edit band removal -> shared ownership closure/removal maps -> one immutable
publication/history entry -> shared layout/cell boxes and view selection/reveal.
The engine owns no menus or recovery. New commands use SDK 0.8.1/widget 0.1.1 and
add no checkpoint fields. See [ordered table work](ROADMAP.md#tables-table-editing-plan).

## Preferred table widths (2026-12-04)

Table tools' automatic reset -> public paged-view width setter -> one canonical
Edit assignment/history. Native separator gestures live wholly in fltk-writer:
current shared cell geometry -> logical hit -> transient guide/twip pair -> one
revision-checked release. No shared document edits occur during drag. Turjan owns
preferred widths, nested minima and all text/cell/PDF geometry. Host codec v10
conditionally stores widths; SQLite schema and exact old profiles remain intact.

See the [complete table plan](ROADMAP.md#tables-table-editing-plan) and
[engine contract](../../turjan-docengine/docs/TABLE-WIDTHS.md). Floating wrap,
spans/merge/split, header pagination, border/shading and captions remain distinct
canonical features to implement, not cosmetic ribbon placeholders.

## Structural selection and first table properties (2026-12-04)

Table tools/context -> fltk-writer view-local selection -> Turjan tracked cell
anchors -> normalized rectangle -> recursive paragraph formatting or atomic
clear/band operations -> immutable publication/history -> shared layout/overlays.
The host uses explicit selected paragraph IDs, never a cross-story TextRange.
Ordinary text selections retain their existing half-open paragraph behavior.

The reusable context hook belongs to fltk-writer, with snapshot/cell/range identity
and GUI-thread coordinates. Application composes native menus and shares command
IDs with the ribbon. Table Properties uses native tabs/controls and a private draft
in [table_properties.cpp](../src/table_properties.cpp.design.md). Widths, physical
alignment/indent and metadata validate through an isolated engine/layout preflight;
OK commits once, Cancel leaves shared state unchanged. No per-cell widgets or
application menus enter the document engine. Static packages rebuild for writer
0.1.3/Turjan 0.10.

Conditional v11 stores complete table properties while preserving exact older
profiles when not needed; SQLite schema is unchanged. Structural selection is
transient. TSV is plain copied text, not structured rich-table paste. Metadata is
retained but tagged-PDF/UIA export is still open. Row/Cell pages, spans/merge/split,
headers, border/shading, floating wrap and captions remain in the
[table plan](ROADMAP.md#tables-table-editing-plan). See
[ADR-067](../../fltk-writer/docs/adr/067-structural-table-selection.md).

## Shared theme and popup correction (2026-12-04)

Typelior now consumes the complete fltk-css CMake target and its embedded Office
and dark themes, just like Penthario. Ribbon roles and compact property-dialog
text are part of those shared library themes too. Typelior has no local CSS
theme/overlay files or generated theme header. Generic menu metrics (10px row spacing, 8px horizontal
item padding), borders, fields and tabs are inherited rather than duplicated.
No fltk-css regression caused the previous compact menu: the host was parsing
its older complete local CSS and omitted the shared theme provider.

The table popup also incorrectly added screen/window displacement to already
window-local coordinates. Fl_Menu_Item::popup does that conversion itself. Mouse
menus now anchor at the click; keyboard menus use the caret anchor, with native
screen-edge fitting. The native fixture checks nonzero window origins, both input
paths, light/dark styling and Dutch menu text. The missing column-distribution
translation is supplied. Canonical geometry, history and SQLite payloads do not
change. Full table functionality remains tracked in [table chapter](ROADMAP.md#tables-table-editing-plan).

## Ordered table implementation and grid queries

[table chapter](ROADMAP.md#tables-table-editing-plan) now orders six milestones and B.1 merge/split gates. Turjan
SDK 0.10.1 centralizes logical lookup for engine selection, band edits and layout;
owned-story traversal remains distinct from grid addressing. No existing public
value layout, UI command, checkpoint version or SQLite schema changes here.
Current tables remain rectangular. Span coverage and atomic content moves must
precede merged-cell UI; see the plan and fltk-writer ADR-068.

## B.1 cell spans, merge and split

Turjan SDK 0.11 owns unique cell stories plus optional explicit coverage; validation,
rectangle closure, atomic block movement/refinement, band edits and snapshot history
remain canonical. fltk-writer 0.1.4 forwards readonly-checked commands and resolves
span-aware separator widths from shared geometry. Typelior owns selection-aware
ribbon/context actions and a private native split dialog. Preflight layout stays
private; OK commits once, Cancel preserves the snapshot. No new custom widget.

One LayoutCell per owner drives text, hits, selection, grid ink and PDF. Vertically
connected spans remain indivisible page bands until later row-pagination work.
Conditional v12 stores complete keyed extents; exact older profiles and the SQLite
schema remain intact. Older applications reject unsupported v12. Static consumers
must rebuild. See the [engine contract](../../turjan-docengine/docs/TABLE-SPANS.md)
and [ADR-069](../../fltk-writer/docs/adr/069-cell-spans-merge-and-split.md).

## B.2 table split/join (2026-12-04)

Application status/context asks Turjan table_split_allowed/table_join_candidate
about the current canonical selection. Dispatch preflights a private Document and
layout, then invokes one readonly-checked fltk-writer split/join command. Turjan
reparents existing owners/rebases spans and supplies separator history maps;
LayoutSession refreshes all shared views from the published snapshot. No app-side
model, new widget, CSS overlay or database schema is introduced.

Independent structural endpoint anchors resolve their current common table owner.
Endpoints on opposite sides of a split are inactive until history reunites them.
The reusable API requires SDK 0.11.1/writer 0.1.5. Exact split/join eligibility,
separator/history and persistence contracts are in
[the engine table design](../../turjan-docengine/docs/TABLE-SPANS.md) and
[ADR 070](../../fltk-writer/docs/adr/070-table-split-and-join.md).

## Vertical cell alignment

The host dispatches ribbon/context Top/Middle/Bottom through the reusable writer
command; Cell properties capture root IDs and edit a private optional draft.
Canonical preflight and a revision-checked transaction combine table/column/cell
changes in one Undo. The engine owns Story metadata and complete-flow geometry;
the host owns conditional v13 recovery, native presentation and translations.
See [ADR 073](../../fltk-writer/docs/adr/073-vertical-cell-alignment.md) and
[recovery](RECOVERY.md). No host-specific ribbon CSS or new widget is introduced.

## Row height workflow

Cell size ? Row height opens the existing native properties dialog directly on
Row. Native callbacks edit private row drafts for one/selected logical rows;
preflight and one revision-checked transaction combine table/width/row/cell edits.
Turjan owns logical height rules, structural inheritance, history and final clip
geometry. Writer consumes those bounds for paint/input overlays; Typelior owns
translated controls and conditional v14 recovery. See
[ADR 074](../../fltk-writer/docs/adr/074-row-heights-and-clipped-cell-flow.md).

## Formatting diagnostics and signed paragraph geometry (2026-12-08)

Home/View toggle -> Application preference -> each writer paged view -> retained
canonical line/source geometry -> screen-only overlay. Writer 0.4.0 exposes a
per-view formatting_marks bool; Typelior chooses synchronized windows and stores
the preference. The normal renderer, PDF, document/history, pagination and raster
cache remain independent. Whitespace edits compare marker geometry as well as
printed ink for bounded damage; a global toggle redraws the canvas once.

Turjan 0.22.3 admits signed physical paragraph left/right indents in the existing
Twips properties. DOCX, inheritance, checkpoints, layout and hit geometry consume
the same values; only paragraph spacing remains nonnegative. Host cm fields and
relative-indent controls preserve negative values. No second coordinate model or
new recovery schema is introduced.

The host supplies readable translated labels for selected diagnostic codes while
retaining unknown detail text and technical identifiers. Acceptance/loss consent
still belongs to the existing strict DOCX workflow. Multiple page text columns,
contextual spacing, hyperlinks, notes, headers and numbering require their own
canonical semantics and remain open in the single roadmap.

## Contextual paragraph flow (2026-12-09)

Paragraph dialog -> optional direct/style flag -> immutable canonical source -> one story-local measured spacing vector -> body/cell/rotated/keep flow -> retained geometry -> screen/PDF. The flag never rewrites authored before/after amounts. Fragment units retain effective gaps rather than recomputing adjacency after splitting. Host codec v23 preserves true/false/absence; the engine stays independent of the UI/recovery database.

## Evaluation target and hyperlink slice

Ctrl+K/context action -> native private draft -> one canonical Edit::set_hyperlink/text edit -> immutable Paragraph spans -> shared history/recovery/DOCX. Native input uses canonical hit geometry and host callbacks for activation/context. Typelior alone owns http/https/mailto/internal-bookmark policy; no import/paint fetches a URI. The complete supplied evaluation target also needs lists, ligatures, endnote and header pictures, tracked in the single ROADMAP.


## Single-level list workflow

Paragraph ribbon/Format Lists -> Application::numbering_command -> one revision-
checked Edit with document-owned counter IDs -> immutable source/history. TextEditor
continues items on Enter and exits an empty item; layout derives labels from authored
reading order after line/page flow. Generated glyphs use existing ink, raster/PDF,
rotation and clip paths without creating selectable source bytes. DOCX owns proper
numbering parts/relationships; recovery v25 owns complete definitions/membership.

The host supplies initial hanging indentation and translated actions. Counter
resolution and all file semantics remain in Turjan; there is no second list model
in the ribbon or widget. Chapter/heading hierarchy is a later milestone.

## Ligatures (2026-12-09)

Font / Advanced now exposes optional ligature policy through existing Fl_Choice,
style draft and canonical character commands. Inherit/Keep existing stays distinct
from explicit None; translated choices cover all 16 combinations. Cancel only
changes the private draft, OK commits once and Undo restores canonical formatting.
Recovery adds conditional v26; DOCX mapping and shaping belong solely to Turjan
0.26 (writer 0.8 rebuilt aggregate consumer). No new widget/library is needed.

The controlled test font is generated locally by optional FontTools/feaLib from
the pinned Liberation Serif input. It has a distinct family/PostScript name,
preserves upstream license notices, and uses unique cloned glyph identities to
discriminate liga/clig/hlig/dlig independently. Source hash is guarded; binaries
and private inputs are not committed. These deliberately mechanical ligature
outlines prove feature routing, not professional typography or Word parity.

## Endnote ownership prerequisite (2026-12-09)

SDK 0.27 / writer 0.9 distinguish endnote ownership while reusing existing note
stories, anchor maps and atomic history. Typelior recovery v27 preserves the new
roles. Numbering, inline reference geometry, note navigation/editing UI and DOCX
mapping are still separate gates. The renderer and strict DOCX path continue to
report/reject unimplemented note content; no invisible note is called supported.
The preceding ligature preview remains an independently qualified delivery.

## Atomic note references (2026-12-09)

SDK 0.28 / writer 0.10 match the enlarged AnchoredObject inline-reference flag.
Headless TextEditor body/cell selection and deletion use one source-addressable
U+FFFC atom; ownership and Undo remain in Turjan. Typelior checkpoint v28 persists
managed note IDs explicitly. Plain copy/paste retains only a literal object scalar,
without cloning note bodies or reference metadata. No clipboard access is performed
by the engine tests.

This completes the source/edit prerequisite only. The paginated view still rejects
note documents until generated marker geometry, note flow and editing contexts are
implemented; DOCX strict admission remains unchanged. No native note UI or complete
Word support is claimed. See ADR 104, the shared ROADMAP and QUALITY evidence.

## Note numbering / appearance policy (2026-12-09)

SDK 0.29 / writer 0.11 match the enlarged DocumentState and installed notes.h API.
Canonical settings and derived source-order decimal/Roman labels remain in Turjan;
reference appearance uses ordinary spans, with new superscript defaults isolated
from prose typing/replacement. Current/complete page contexts are required for page
restarts. The host persists nondefault policy via conditional v29 and translates
new DOCX diagnostic groups. Actual note paint/pagination, native note contexts,
body-marker/separator mapping and rich clipboard remain explicit roadmap gates.
No runtime dependency or new widget is introduced. See ADR 105 and QUALITY.

```mermaid
flowchart LR
    Edit["Turjan Edit / history"] --> Policy["Canonical NoteSettings"]
    Edit --> Slots["Owned source slots + character spans"]
    Policy --> Labels["notes.h: derived NoteLabel values"]
    Slots --> Labels
    Context["Revision-bound primary page occurrences"] --> Labels
    Policy <--> DOCX["Bounded DOCX settings mapper"]
    Policy <--> Recovery["Typelior checkpoint v29"]
    Labels --> Flow["Shared endnote layout / screen / PDF"]
```

Managed LTR endnote geometry now reuses the shared paragraph/table flow. Footnote
page reservation and actual note DOCX parts remain separate gates. There is no
UI-owned numeral cache or duplicated numbering authority.
