# Phase 4.1 progress - initial editor and Typelior application

Updated 2026-11-29. Basic editing/recovery and the first application shell are
implemented. Step 4.1 remains **in progress** because platform input qualification
and navigation refinements are still open. The [roadmap](../../fltk-writer/roadmap.md)
contains the shared checkboxes and current position.

## Delivered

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

## Automated evidence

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

## Remaining qualification

Real Windows IME/dead-key candidate UI, cancellation/CJK fallback coverage,
external system clipboard, visual-bidi/word navigation and queued vertical keys
while layout is pending remain open. Tests qualify the FLTK adapter, not those
OS interactions. Disk-full/power-loss hardware fault injection, other platforms,
clean-machine packaging and mixed character runs remain later work; DOCX open/save followed on 2026-12-07 (see DOCX-PLAN.md).

Current architecture: [editing](../../fltk-writer/docs/EDITING.md) and
[host recovery](RECOVERY.md). The independent engine repository migration is now qualified below; the
pre-extraction evidence above remains its documented baseline. No Word parity or representative performance claim is made.

## Engine extraction qualified (2026-11-29)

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

## Typing repaint corrected (2026-11-29)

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

## Themed selection and paragraph alignment (2026-11-29)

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

## Neutral scrollbars and logical word commands (2026-11-29)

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

## Atomic word deletion (2026-11-29)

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

## First editable rectangular tables (2026-11-29)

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

## Owned image resource foundation (2026-11-29)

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

## Reusable native ribbon introduced (2026-11-29)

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

## Table row/column insertion (2026-11-30)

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

## Nested tables delivered (2026-11-30)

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

## Functional Home font/style/paragraph controls (2026-11-30)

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

## Reusable ribbon foundation adopted (2026-11-30)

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

## Flat style gallery and expanded grid (2026-11-30)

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

## Compact ribbon height (2026-11-30)

Ribbon height now fits its selected page: normally 150 instead of 166 logical
pixels, with additional clearance only for native horizontal overflow. After
constructing/theming the actual view, Application calls layout_chrome to place it
immediately beneath the fitted ribbon. Subsequent height callbacks resize only
chrome/view geometry. Source/installed app tests pass 13/13 each; actual light/dark,
grid/narrow captures and the embedded-font PDF proof pass. No authored layout or
storage format changes.

## Selected word/letter formatting and typing attributes (2026-11-30)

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

## Managed paragraph styles (2026-11-30)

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

## Focused style editors and three-state inheritance (2026-12-01)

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

## Installed fonts and direct Modify-style controls (2026-12-01)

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

## Missing font variants corrected (2026-12-01)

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

## Independent searchable font chooser (2026-12-01)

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

## Theme-consistent controls and ribbon settings (2026-12-01)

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

## Flat native appearance and compact functional Font group (2026-12-01)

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

## Native dropdown consistency (2026-12-01)

- [x] Retain FLTK widgets and unify compound-field frame, arrow size and fill.
- [x] Style actual native split/command menus with the ribbon action rules.
- [x] Clear menu press state after native cancellation, retain callback lifetimes.
- [x] Reserve separate Aa label/arrow space and paint centered group captions once.

CSS 0.1.3, fontchooser 0.1.2 and ribbon 0.3.1; no engine/checkpoint/SQLite changes.
See [ADR-052](../../fltk-writer/docs/adr/052-consistent-native-dropdown-composition.md).

## Color palettes and font hierarchy (2026-12-01)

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

## Book character typography (2026-12-02)

The Font dialog now includes functional Advanced controls for horizontal scale, tracking, manual baseline and kerning policy/threshold. Shared native style/selection drafts resolve through Turjan 0.6 and the canonical preview; command routing, mixed state, typing and conditional v7 SQLite checkpoint payloads retain the same properties. See [contract, architecture, qualification and limits](../../../turjan-docengine/docs/BOOK-TYPOGRAPHY.md). Paragraph direct/style dialog convergence and canonical line spacing/text-flow are the next package.

## Shared Paragraph dialog, first slice (2026-12-02)

Direct formatting and style definitions now use one private native composition
for alignment, side/first-line/hanging indents, before/after spacing, page-break
and live canonical preview. Tabs opens the existing editor; nested OK remains
private until Paragraph OK. Empty/gray means keep or inherit according to context.
Mixed state, explicit false/empty, atomic Undo and unsupported cell-break rollback
are qualified. No new engine or checkpoint/SQLite format is introduced here.
Canonical configurable line spacing and remaining text-flow rules are next;
this first slice does not claim their behavior or complete Word-dialog parity.
See [decision and next steps](../../fltk-writer/docs/adr/059-shared-paragraph-dialog.md).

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

## Simple row continuation checkpoint (2026-12-05)

Row pagination takes priority over further keyboard range selection. Engine SDK
0.18.0 / writer 0.1.12 introduce opt-in per-row permission and independent whole-line
cell cursors. Typelior adds Row properties and conditional v20 persistence. Source
IDs/UTF-8 offsets remain shared by paint, input, selection, history and PDF.

This first profile supports top-aligned horizontal direct paragraphs, automatic/
minimum height, different fonts, short/blank cells, horizontal merges and repeated
headers. It guards exact/vertical-span/nested/rotated/center-bottom/keep-next flow
instead of approximating unsupported constraints. Full recursive pagination,
physical input/DPI qualification and the other broad gates remain open.
See TABLE-EDITING-PLAN.md, engine TABLE-ROW-CONTINUATIONS.md and writer ADR 082.
Actual validation results are recorded in QUALITY.md after test completion.

Qualification completed for this bounded profile: source/installed host 33/33
each, layout/PDF 27/27 plus final accented/soft-wrap checks 2/2, viewport 6/6 plus
final native fixture 1/1, installed core 1/1. See QUALITY.md. All broad recursive
flow/physical-input gates remain open.

## Cell paragraph link checkpoint (2026-12-05)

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

## Tall span-row flow and row/cell property controls (2026-12-06)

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

## Cell wrap/fit and table-default margins (2026-12-07)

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

## Source-backed architecture and Word policy report (2026-12-07)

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
