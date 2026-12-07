# Module map

Start with [current architecture](ARCHITECTURE.md) for the actual boundaries and
end-to-end edit flow. Current host modules added by the paragraph increment:

| Source | Responsibility |
| --- | --- |
| [application.h](../src/application.h) | Private ownership and command declarations |
| [paragraph_properties.cpp](../src/paragraph_properties.cpp) | Paragraph/Tabs composition, units and preview |
| [property_dialog.h](../src/property_dialog.h) | Concrete private modal/control helpers |
| [docx_files.h](../src/docx_files.h) | Headless DOCX workflow: bounded read, atomic write, open into the live document, save, issue summary |
| [docx_actions.cpp](../src/docx_actions.cpp) | File menu actions: choosers, omission dialog, title, status |
| [docx_workflow.cpp](../tests/model/docx_workflow.cpp) | Open/undo, recovery codec, omissions, atomic save, failures |
| [docx_files.cpp](../tests/ui/docx_files.cpp) | Native smoke: real files, shared views and layout |
| [tests/docx](../tests/docx/README.md) | Engine DOCX contracts, hostile input, mutations, fixtures |
| [application_smoke.cpp](../tests/ui/application_smoke.cpp) | Real application fixture probes/captures |
| [application_probe.cpp](../tests/recovery/application_probe.cpp) | Isolated recovery restart probe |
| [line-spacing model](../tests/model/line_spacing.cpp) | Inheritance, mixed state and history |
| [line-spacing layout](../tests/layout/line_spacing.cpp) | Real-font geometry/output |
| [independent verifier](../tests/layout/verify-line-spacing.py) | Produced PDF coordinates and pixels |

Opening and saving a DOCX file is one chain: File menu (main.cpp) -> `Application::open_docx_dialog`
or `save_docx_file` (docx_actions.cpp, chooser and confirmations) -> `load_docx` / `store_docx`
-> `typelior::open_docx` / `save_docx` (docx_files.cpp) -> `turjan::import_docx` +
`Edit::replace_document`, or `turjan::export_docx` + atomic file write. The plan and
limits are in [DOCX chapter](ROADMAP.md#docx-docx-support-plan).

The existing module/history index follows.

| Source | Responsibility | Design |
| --- | --- | --- |
| [CMakeLists.txt](../CMakeLists.txt) | Source/installed writer consumption and native tests | [design](../CMakeLists.txt.design.md) |
| [main.cpp](../src/main.cpp) | Application lifecycle, menus, commands, status and smoke | [design](../src/main.cpp.design.md) |
| [integration.cpp](../tests/integration.cpp) | Application-level public-API engine/view scenarios | [design](../tests/integration.cpp.design.md) |
| [generate.py](../tests/reference/generate.py) | Synthetic Word reference input packages | [design](../tests/reference/generate.py.design.md) |

The [development guide](DEVELOPMENT.md) describes ownership and the complete command
path. Engine implementation lives in turjan-docengine; native adapters live in
fltk-writer and application-level headless/integration scenarios live here.

Optional [Word capture](../tests/reference/capture-word.ps1) has an adjacent
[design](../tests/reference/capture-word.ps1.design.md); it is separate from mandatory tests.

The optional headless [typography experiment](../poc/typography/README.md) contains
its own [CMake design](../poc/typography/CMakeLists.txt.design.md) and
[source design](../poc/typography/main.cpp.design.md), with source hashes and exact
standalone dependency build commands. It does not modify the application's targets.

[Headless model scenarios](../tests/model/bookmarks.cpp) exercise bookmarks and
semantic fields; [source design](../tests/model/bookmarks.cpp.design.md) and
[standalone build design](../tests/model/CMakeLists.txt.design.md) explain ownership,
synthetic layout contexts and the installed-core boundary.

## Completed phase 2 proof modules

| Module | Responsibility | Design |
| --- | --- | --- |
| [capture-word.py](../tests/reference/capture-word.py) | Owned COM worker and capture manifest | [design](../tests/reference/capture-word.py.design.md) |
| [run-word-capture.py](../tests/reference/run-word-capture.py) | Bounded worker and identity-checked cleanup | [design](../tests/reference/run-word-capture.py.design.md) |
| [verify-runner.py](../tests/reference/verify-runner.py) | Disposable-child cleanup refusal checks | [design](../tests/reference/verify-runner.py.design.md) |
| [verify-baseline.py](../tests/reference/verify-baseline.py) | Offline input/observation regression | [design](../tests/reference/verify-baseline.py.design.md) |
| [verify-capture.py](../tests/reference/verify-capture.py) | Independent DOCX/PDF inspection and previews | [design](../tests/reference/verify-capture.py.design.md) |
| [TypeliorCapture.bas](../tests/reference/TypeliorCapture.bas) | Optional synthetic macro experiment, not executed | [design](../tests/reference/TypeliorCapture.bas.design.md) |
| [try-word-macro.ps1](../tests/reference/try-word-macro.ps1) | Existing-policy macro import probe | [design](../tests/reference/try-word-macro.ps1.design.md) |
| [Structure main](../poc/structure/main.cpp) | Story/object schema and history boundary experiment | [design](../poc/structure/main.cpp.design.md) |
| [Structure build](../poc/structure/CMakeLists.txt) | Independent installed-core proof | [design](../poc/structure/CMakeLists.txt.design.md) |
| [Rendering main](../poc/rendering/main.cpp) | Shared positioned image/PDF producer | [design](../poc/rendering/main.cpp.design.md) |
| [Rendering verifier](../poc/rendering/verify.py) | Font/Unicode/raster geometry checks | [design](../poc/rendering/verify.py.design.md) |
| [Rendering build](../poc/rendering/CMakeLists.txt) | Optional backend/proof dependencies | [design](../poc/rendering/CMakeLists.txt.design.md) |
| [Cairo repair](../poc/rendering/cairo-win32-no-dwrite.patch) | Bounded external Windows build fix | [design](../poc/rendering/cairo-win32-no-dwrite.patch.design.md) |

The [consolidated results](ROADMAP.md#stage2-phase-2-results-and-phase-3-entry-gate) distinguish prototypes from production
APIs and record why graph topology must join canonical document history.


- [Canonical structure scenarios](../tests/model/structure.cpp),
  [design](../tests/model/structure.cpp.design.md).
- [Installed shaping scenarios](../tests/shaping/runs.cpp),
  [design](../tests/shaping/runs.cpp.design.md),
  [CMake design](../tests/shaping/CMakeLists.txt.design.md).
- [Phase 3 progress](ROADMAP.md#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered): canonical model and run-adapter evidence,
  with explicit basic-profile limits and the next native viewport task.


- [Layout scenarios](../tests/layout/paragraphs.cpp),
  [design](../tests/layout/paragraphs.cpp.design.md).
- [Layout test build](../tests/layout/CMakeLists.txt),
  [design](../tests/layout/CMakeLists.txt.design.md).
- [Synthetic font fixtures](../tests/layout/subset-font.py),
  [design](../tests/layout/subset-font.py.design.md).
- [Canonical output](../tests/layout/output.cpp),
  [design](../tests/layout/output.cpp.design.md).
- [Independent PDF check](../tests/layout/verify-output.py),
  [design](../tests/layout/verify-output.py.design.md).

- [Preview font API](../src/fonts.h), [design](../src/fonts.h.design.md),
  [build-time embedding](../cmake/embed-fonts.cmake),
  [design](../cmake/embed-fonts.cmake.design.md),
  [provenance](../resources/fonts/manifest.json.design.md).
- [Installed viewport build](../tests/viewport/CMakeLists.txt),
  [design](../tests/viewport/CMakeLists.txt.design.md).
- [Native viewport scenarios](../tests/viewport/viewport.cpp),
  [design](../tests/viewport/viewport.cpp.design.md).
- [Independent screen/PDF verification](../tests/viewport/verify-screen.py),
  [design](../tests/viewport/verify-screen.py.design.md).

[Viewport test setup](../tests/viewport/README.md) and writer's
[architecture](../../fltk-writer/docs/VIEWPORT.md) trace shared layout/independent views.

- [Headless editing scenarios](../tests/model/editing.cpp),
  [design](../tests/model/editing.cpp.design.md).
- [Word deletion scenarios](../tests/model/word_delete.cpp),
  [design](../tests/model/word_delete.cpp.design.md): Unicode, paragraph/history and reference restoration.
- [Native editing scenarios](../tests/viewport/editing.cpp),
  [design](../tests/viewport/editing.cpp.design.md).
- [Checkpoint codec](../src/checkpoint_codec.h),
  [API design](../src/checkpoint_codec.h.design.md),
  [implementation](../src/checkpoint_codec.cpp), [design](../src/checkpoint_codec.cpp.design.md).
- [Recovery owner](../src/recovery.h), [API design](../src/recovery.h.design.md),
  [implementation](../src/recovery.cpp), [design](../src/recovery.cpp.design.md).
- [Recovery build](../cmake/Recovery.cmake), [design](../cmake/Recovery.cmake.design.md),
  [SQLite provenance](../cmake/sqlite-source.json.design.md).
- [Recovery scenarios](../tests/recovery/recovery.cpp),
  [design](../tests/recovery/recovery.cpp.design.md),
  [test build](../tests/recovery/CMakeLists.txt.design.md).
- [Application restart/interruption](../tests/recovery/application.py),
  [design](../tests/recovery/application.py.design.md).
- [Presentation](../src/presentation.h), [API design](../src/presentation.h.design.md),
  [implementation](../src/presentation.cpp), [design](../src/presentation.cpp.design.md).
- [Shared UI themes and ribbon roles](../../fltk-css/docs/THEMES.md),
  consumed directly by Presentation; no local theme files.

[Recovery architecture](RECOVERY.md) explains the normal working document and
SQLite publication, retention, validation and exact storage/qualification limits.

Initial rich-content scenarios:

- [Editable tables](../tests/model/tables.cpp),
  [design](../tests/model/tables.cpp.design.md): story boundaries, cell commands and history.
- [Table layout/PDF producer](../tests/layout/tables.cpp),
  [design](../tests/layout/tables.cpp.design.md), plus
  [independent verification](../tests/layout/verify-tables.py),
  [design](../tests/layout/verify-tables.py.design.md).
- [Owned image resources](../tests/model/images.cpp),
  [design](../tests/model/images.cpp.design.md): decoded pixel ownership, history and import.

Native editing/repaint, isolated recovery and app smoke also cover the table slice.
Image resource persistence is tested headlessly; image layout/input are still open.

- [Ribbon icons](../src/ribbon_icons.h), [design](../src/ribbon_icons.h.design.md):
  original app SVG geometry, rendered/owned by reusable SvgButton.
- [fltk-ribbon](../../fltk-ribbon/API.md): native presentation-only Group/Page/Ribbon;
  the app owns command bindings, context state and translated/theme values.

[Insertion/formatting capability map](INTERFACE-CAPABILITIES.md) connects the planned
Insert/Table Design/Table Layout workflows to their actual engine, viewport,
reusable-control and host responsibilities. It is a direction document, not a
qualification result for unimplemented controls.

Home formatting modules:

- [formatting.h](../src/formatting.h), [API design](../src/formatting.h.design.md),
  [implementation](../src/formatting.cpp), [design](../src/formatting.cpp.design.md):
  touched paragraph targets, mixed summary, optional patches, copied presets and units.
- [Formatting tests](../tests/model/formatting.cpp), [design](../tests/model/formatting.cpp.design.md):
  shared headless policy and atomic/history/reference contracts.
- [Actual Home/PDF proof](../tests/model/verify-home-output.py),
  [design](../tests/model/verify-home-output.py.design.md): native smoke plus independent
  embedded-font/text inspection and optional render/capture artifacts.

## Ribbon resources and responsive composition

- [Ribbon component API](../../fltk-ribbon/API.md) owns measured columns, split menus,
  galleries and responsive retained-control panels.
- [Pinned SVG resources](../resources/icons/README.md) provide fourteen coherent
  MIT artwork files with local provenance/hashes/license/notice.
- [embed-icons.cmake](../cmake/embed-icons.cmake) and
  [design](../cmake/embed-icons.cmake.design.md) verify/compile offline markup.
- [ribbon_icons.h](../src/ribbon_icons.h) adapts foreground contrast; the existing
  toolbar owns raster images and CSS adapters own hover/checked/active presentation.

Application commands/history remain in main/formatting; the component owns no
Document or style definitions. fltk-cell is not used for widget layout.

## Style gallery previews and grid

The reusable ribbon's [GalleryItem painter](../../fltk-ribbon/src/gallery_item.cpp.design.md)
and [grid controller](../../fltk-ribbon/src/gallery_popup.cpp.design.md) replace the
old plain-button gallery/separate choice. The host owns preset names, approximate
native preview typography, translations, checked state and canonical commands.
The API 0.2 viewport is explicitly lent through scroll(), and clients rebuild.

## Character command and output chain

- [Engine span/maps](../../../turjan-docengine/src/character_format.cpp.design.md)
  provide canonical font overrides, effective values and COW edit transforms.
- [TextEditor](../../../turjan-docengine/include/turjan/text_editor.h.design.md)
  owns selected-grapheme commands and each window's pending typing attributes.
- main.cpp routes character controls there; formatting.cpp retains paragraph/
  preset policy. Native widget input and renderer consume the same engine state.
- [Host codec](../src/checkpoint_codec.cpp.design.md) preserves old payload reads
  and adds conditional v3 spans without a SQL schema change.
- [Core tests](../tests/model/characters.cpp.design.md),
  [actual layout fixture](../tests/layout/characters.cpp.design.md) and
  [independent PDF proof](../tests/layout/verify-characters.py.design.md) qualify
  distinct command/output boundaries. Native input/repaint/recovery remain covered.

[ADR-042](../../fltk-writer/docs/adr/042-selected-character-formatting.md) records
reuse, SDK 0.2 migration, backward reading and the bounded current profile.

## Managed styles

[style_dialog.h](../src/style_dialog.h.design.md) defines private owned draft/results;
[style_dialog.cpp](../src/style_dialog.cpp.design.md) composes existing native controls
and illustrative preview. main.cpp captures revision/range and publishes one style
command, refreshes actual preset-key gallery labels/fonts and preserves focus.
formatting.cpp registers default definitions on use; Turjan owns all resolution and
usage/history semantics. checkpoint_codec persists optional fields/links in v4.
[styles.cpp](../tests/model/styles.cpp.design.md), actual app manager smoke and
layout/PDF/recovery consumers qualify those boundaries.

## Nested property editors

[style_properties.h](../src/style_properties.h.design.md) defines private page and
pure draft-resolution contracts. [style_properties.cpp](../src/style_properties.cpp.design.md)
composes Font/Paragraph/Tabs and maps tri-state controls to existing optional engine
properties. style_dialog.cpp owns the main draft/Format menu; main.cpp alone commits
it. The standalone checkbox lives in
[fltk-css](../../fltk-css/fltk_tristate_check_button.h.design.md), not Typelior.
The original style_dialog result API, engine SDK 0.3 and host payload v4 are retained.

## Installed fonts and canonical draft previews

[FontCatalog](../src/font_catalog.h.design.md) discovers Windows metadata and lazily
owns exact faces; its [implementation](../src/font_catalog.cpp.design.md) alone
depends on DirectWrite. formatting.font_families supplies shared UI names while
headless tests retain bundled names. main.cpp validates candidate edits, ensures
resources and advances the shared LayoutSession font generation before authoring.
[StylePreview](../src/style_preview.h.design.md) composes a borrowed Fl_Box with
canonical synthetic layout/raster; [implementation](../src/style_preview.cpp.design.md).
The direct Modify-style controls and nested Font child use it instead of native
approximation. [OS proof](../tests/fonts/system.cpp.design.md) and
[independent verifier](../tests/fonts/verify.py.design.md) keep feature tests here.
See [font architecture](FONTS.md) for the complete action/data flow and limits.

## Missing bold/italic fallback

FontCatalog now chooses the closest real face, preferring actual B/I designs, and
passes only missing effects as immutable FontSynthesis. Turjan owns all metrics/
ink/PDF behavior. The same StylePreview automatically follows this policy. No UI
widget, authored property or persistence layer is added. SDK 0.3.2 and
[ADR-046](../../fltk-writer/docs/adr/046-missing-font-style-synthesis.md) record the
correction to the earlier strict real-face policy.

## Reusable font-family chooser

[font_chooser.h](../src/font_chooser.h.design.md) configures the independent widget;
[font_chooser.cpp](../src/font_chooser.cpp.design.md) owns bounded canonical name
masks and session MRU wiring. [fltk-fontchooser](../../fltk-fontchooser/README.md)
owns native input/lists/events only. FontCatalog.load supplies preview-only exact
resources without advancing document generation; main.cpp alone applies confirmed
character commands. Home, Modify style and Font all use the same host adapter.
Writer/Turjan remain independent of this host UI component.

## Appearance workflow

Home -> private candidate/font validation -> canonical TextEditor patch -> immutable
layout -> shared renderer -> paginated view. Style Font uses the same property draft/
preview with inherited definitions. checkpoint_codec appends bounded v5 data; theme
CSS and runtime icon swatches stay host presentation. The
[capability map](STYLE-CAPABILITIES.md) records limits; the
[engine architecture](../../../turjan-docengine/docs/CHARACTER-APPEARANCE.md) explains
independent model/layout/paint ownership.

- [fltk-colorchooser](../../fltk-colorchooser/docs/MODULES.md) owns reusable native
  palette/byte-RGB/hex/standard/custom interaction. main applies confirmed colors;
  style_properties keeps them in a private draft until parent OK. The engine owns
  their existing canonical RGB/automatic properties, persistence and output.

## Styles pane (2026-12-02)

[StylePane contract](../src/style_pane.h.design.md) and
[implementation](../src/style_pane.cpp.design.md) compose existing native/ribbon
rows; [fltk-dock](../../fltk-dock/docs/API.md) owns placement and windows.
Application commands own canonical edits. [Draft dialog](../src/style_dialog.cpp.design.md)
and [private previews](../src/style_preview.cpp.design.md) are shared with the pane.

## Styles table and window utilities

[Style table](../src/style_pane.cpp.design.md) uses existing Fl_Table/fltk-cell;
[resource previews](../src/style_preview.cpp.design.md) retain no per-row widgets.
[Native regression](../tests/ui/style_pane.cpp.design.md) owns interaction/damage
qualification. [fltk-utils](../../fltk-utils/README.md) owns monitor-keyed rectangle
storage; Application owns Escape/close and normal preference access policies.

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

## Current paragraph and architecture increment

See [current responsibilities and contracts](ARCHITECTURE.md) for SDK 0.7 line spacing, private host dialog composition, optional native numeric controls, recovery compatibility and explicit remaining architecture/performance work.

## Formatting and localization

[Detailed formatting plan](ROADMAP.md#formatting-formatting-dialogs-delivery-plan) tracks appearance separately from
engine-backed Word paragraph/typography behavior. [Translations](TRANSLATION.md)
describes Presentation -> built-in catalog -> copied native chrome.
[translations.h](../src/translations.h.design.md) owns the lookup contract;
[translations.cpp](../src/translations.cpp.design.md) owns current Dutch message values.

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
must rebuild. See the [engine contract](../../../turjan-docengine/docs/TABLE-SPANS.md)
and [ADR-069](../../fltk-writer/docs/adr/069-cell-spans-merge-and-split.md).

## B.2 table split/join (2026-12-04)

- src/main.cpp: Structure ribbon, canonical eligibility and private layout preflight.
- src/table_properties.cpp: same split/join actions in replaceable native context.
- src/translations.cpp: compact Dutch captions and failure guidance.
- tests/model/table_topology.cpp: owner/reference/gap/history and sustained campaigns.
- tests/ui/table_selection.cpp: readonly and two actual shared views, body/nested.
- tests/recovery/recovery.cpp: existing ordered-block/v12 representation reopened.
- tests/layout/tables.cpp and reference/*table-topology.py: current geometry/PDF
  and observed Word operation comparison. See adjacent per-file designs and
  [ADR 070](../../fltk-writer/docs/adr/070-table-split-and-join.md).

Turjan owns topology/history; writer exposes reusable view commands; the host
supplies workflow/translation/storage. No reusable widget is duplicated here.

Table ribbon refresh: src/main.cpp composes the existing commands/columns/menu; resources/icons/manifest.json owns pinned SVG provenance; existing ribbon/toolbar/CSS libraries retain widget appearance and geometry. No engine module changes.

Word-reference refinement: main.cpp owns native menu composition/eligibility; ribbon_icons.h adapts SVG theme tokens; resources/icons/layout_* owns original MIT vector geometry. Generic split-menu keyboard policy is in fltk-ribbon controls.cpp. See ADR 072 and adjacent designs.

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


## Table sizing and appearance (2026-12-04)

`src/table_appearance.cpp` composes border/shading/preset controls, a canonical sample preview and one atomic accept transaction. `table_properties.cpp` owns physical/relative sizing, rows, vertical alignment and margins; writer owns direct gestures. See engine TABLE-APPEARANCE.md and TABLE-WIDTHS.md for model contracts.


## Cell text orientation (2026-12-05)

The cell-direction workflow runs Cell properties -> private Document checkpoint/edit -> canonical layout preflight -> expected-revision edit -> shared LayoutSession -> projected renderer/writer geometry. Untouched mixed values and Cancel preserve each owner; nested tables keep separate direction.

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

## Table insertion and explicit scope (2026-12-05)

Insert/Table uses a shared `fltk-utils::SizeMenu` with a 10x8 rectangle picker.
Hover previews dimensions without editing. Arrow keys/Home/End choose a rectangle;
Enter/Space commit once; Escape/outside dismissal preserve source and restore
modal/grab/focus. The menu's further action opens native OptionalNumber fields
for 1..64 integral rows/columns. Exact counts remain constrained by available
page/cell width. Both paths use the same host insertion preflight on a private
Document/TextEditor and synchronous canonical layout, then one real view command.
Cancel, readonly and preflight failure publish nothing. A changed document while
the picker is open rejects its selection rather than silently targeting new text.

FLTK-utils owns primitive input/drawing and popup lifetime; Typelior owns labels,
theme callback, current source/revision, numeric dialog and commands. Existing
ribbon SplitButton composes the standard SVG action and native menu arrow. No
engine/SQLite/CSS dependency enters the utility. Source and installed utility
contracts exercise light/dark, four FLTK screen scales and popup restoration.
These synthetic native events are not physical mouse/keyboard qualification.

Deletion menus name selected rows/columns and their count; deleting the table and
its contents is separate from clearing selected cell contents. Readonly disables
destructive ribbon controls. See [table chapter](ROADMAP.md#tables-table-editing-plan) for remaining professional
row/cell, full physical/DPI, floating toolbar and accessibility gates.

## Contextual table design and menu images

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

Table properties use [table_cell_widths.cpp](../src/table_cell_widths.cpp.design.md)
for pure selected-span-to-shared-grid conversion. The modal remains private until
canonical preflight and one revision-checked commit. SDK 0.18.5 owns tall logical
row fragments; writer 0.1.13 consumes the existing geometry contract.

Cell policy is canonical in Turjan++; layout derives inline fit geometry and the
Cairo renderer consumes it. Table property subdialogs edit only private drafts.
checkpoint_codec conditionally persists new semantics as v21; recovery still owns
background SQLite publication. See writer ADR 088 and per-source designs.

Architecture snapshot and diagrams: [7 December 2026](ARCHITECTURE-STATUS-2026-12-07.md).
Word cell probes are separated into deterministic input generation, optional bounded
capture, reviewed observation extraction, native model counterparts and an offline
policy verifier. The latter is not a production DOCX adapter.

## Nested tall-row increment (2026-12-07)

SDK 0.19.2 reuses the row/span planner recursively; writer API 0.1.14 and checkpoint v21 are unchanged. Typelior owns `tests/layout/nested_row_fragments.cpp`, its independent PDF verifier, `tests/viewport/nested_row_fragments.cpp` and source-hashed Word observation equipment. Synthetic native tests use the process-local input boundary and observe deferred reveal timers. See [table chapter](ROADMAP.md#tables-table-editing-plan) and QUALITY.md for final campaigns and conservative packing/header-policy differences. Static source and installed consumers must rebuild.

## Placement/corpus increment (2026-12-07)

Floating placement reuses canonical AnchoredObject/FrameGeometry and a private validated draft. The independent corpus package layer is owned by tests/corpora and does not call an engine importer. See [floating-unit chapter](ROADMAP.md#floating-floating-units-shared-foundation-and-delivery-plan) for pending flow/rendering/Word mapping boundaries.

## D2 preservation and file association (SDK 0.20.2)

Replacement notifications survive Undo/Redo and grouped history. Typelior uses them to require Save As across Open history boundaries, while ordinary edits retain their file association. Save rejects a changed snapshot after modal approval before writing. DOCX conversion retains narrow/equal saved grids and distinguishes actual RGB fallbacks from unresolved theme colors. Canonical state and recovery versions are unchanged; rebuild consumers with the updated Change header. Qualification is recorded in Typelior QUALITY.md.


## Modern percentage-width qualification (SDK 0.20.3)

Native layout and DOCX share the containing-text basis and export selects mode
15. Legacy percentage import is an explicit unsupported decision. The installed
layout test profile produces actual engine DOCX/native PDFs and independently
checks retained source-hashed Word measurements; it does not hide border deltas.
See source designs, the shared ROADMAP and QUALITY. The host still owns file and
loss decisions; no second model, checkpoint or widget geometry is added.

## Rotated navigation and native-test correction (writer 0.1.16)

Explicit view selection clears its previous physical arrow-navigation goal.
The host's synthetic non-text keys now carry an empty text payload/reset compose
state and restore all FLTK globals; native Windows polling could otherwise leave
printable bytes behind even when dispatch was suppressed. Normal application
compose/key behavior and canonical state are unchanged. A source-invariant,
installed two-window regression covers both rotations, reverse/Shift arrows and
zoom. Source designs and Typelior ROADMAP/QUALITY retain scope and evidence.

## Local DOCX/PDF preservation tools

[tests/docx/fixtures.h](../tests/docx/fixtures.h) shares synthetic OPC creation
between model and native safety tests. [render.cpp](../tests/docx/render.cpp)
strictly imports, checks recovery, renders with the existing FontCatalog/engine
and writes a geometry fingerprint. [private_corpus.py](../tests/docx/private_corpus.py)
uses explicit private input copies for two save/reopen cycles and adjacent Word
PDF page counts. Supplied files stay local/read-only and outside release content.
The source designs describe exit codes and unsupported-versus-failure policy.

## Consistent document selection

The host format_targets function asks TextEditor for selected paragraphs when
mixed block scope is active. The table ribbon is not tied to a mixed range's last
cell. fltk-writer sends native Ctrl+A/drag endpoints to the engine and consumes
canonical BlockSelection boxes. New tests/model/block_selection.cpp and
 tests/viewport/document_selection.cpp document both command and actual UI paths.
