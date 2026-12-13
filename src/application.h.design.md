# Private application ownership

Application is Typelior's concrete host coordinator, not an installed SDK API.
The header declares lifecycle, command/status/font/style workflows and the exact
owned/borrowed members shared by production and explicit fixture implementations.
It uses qualified canonical engine types and introduces no alternate text model.

Document/Presentation/window/session/controllers are owned. FLTK owns child widgets;
their raw pointers are borrowed. Presentation outlives window children. Connection
disconnects before other owned members die. The out-of-line destructor cancels
timers and borrowed dock callbacks while their targets still exist.

run() uses the constructor's smoke_ flag as its single mode authority; normal
startup never installs the fixture input filter. run_smoke and recovery_test are
implemented under tests/ and retained for the existing diagnostic CLI. This private
declaration allows those probes to exercise the actual application without keeping
their large bodies in main.cpp. It does not make them public component contracts.

See [architecture](../docs/ARCHITECTURE.md) and [production flow](main.cpp.design.md).

## Language ownership

language(tag) is an owner-thread host action. control_menu_ids_ retains original
message IDs alongside borrowed native menus/indexes; those menus are window-owned.
The preferences owner exists only for ordinary runs. No translation or preference
state enters the engine model or worker threads.

## Gallery image ownership

GalleryPreview owns one resource-only StylePreview per borrowed GalleryItem.
The cache retains resolved formatting/caption/dimensions/density. GalleryItem borrows
image(); detach before replacement/removal and during the Application destructor,
while FLTK children still exist. refresh_style_previews runs on the GUI owner thread.
The synthetic test_style_gallery method is called only from the explicit smoke path.

## Preferred table widths (2026-12-04)

automatic_columns is a host command for the active cell's table. The private
native test_table_resizing implementation is diagnostic-only under tests/ui; no
engine gesture or transient state lives in Application.

## Structural tables (2026-12-04)

Command IDs now include structural cell/row/column/table selection, clear contents, column distribution and Table Properties. format_targets supplies either recursive structural IDs or ordinary half-open text targets. Private context/dialog entrypoints live in table_properties.cpp; the native selection probe is test-only. Application still owns presentation and each view callback lifetime.

## B.1 spanning cells (2026-12-04)

Add Merge/Split commands and the split_cell_dialog host workflow. The same commands are used by native context and table ribbon, with selected-owner state and readonly policy.

## B.2 (2026-12-04)

Add table_split/tables_join commands to the existing host dispatcher. Engine queries and writer methods supply behavior; no new dialog or application topology state.

## Word reference refinement (2026-12-04)

Add UI-only table_select_menu/table_delete_menu commands and borrowed native selection/deletion/join menu pointers. FLTK parents own the controls. Opening choices never mutates the canonical document; item callbacks execute existing editing commands. None of these enum values/pointers is persisted.

## Vertical cell alignment (2026-12-04)

Add top/middle/bottom host commands. The canonical editor owns cell scope and formatting, while the host composes reusable SVG controls and native property/context workflows.

## Row heights (2026-12-04)

Add row-height settings and a Row-page entry flag on the existing table property workflow. Application owns native presentation; engine owns authored values/geometry.

## Table sections 1.2/1.3: sizing and cell geometry

Add distribution, content/window/fixed-width and cell-margin host commands. Existing table dialog can open its Table, Row or Cell page.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../docs/ROADMAP.md#tables-table-editing-plan).

## Repeated header increment (2026-12-05)

Header rows command routes to the Row properties draft; source state remains engine owned.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Borrowed size menu, popup source snapshot and insertion methods stay host-owned; utility has no document knowledge.

## Contextual design and native icons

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

The picker revision is a uint64_t rather than an owned Snapshot; closed chrome
does not unnecessarily retain old document graphs.

## DOCX file actions (2026-12-07)

Application gained the File-menu workflow declared next to `test_style_gallery`:
`open_docx_dialog`, `save_docx_file`, `load_docx`, `store_docx`, `confirm_omissions`,
`confirm_replace`, `report_file_error`, `update_title`, `update_docx_menu`,
`remember_docx_directory` and the test hook `test_docx_files`. State: `docx_path_` (file
last opened or saved), `docx_saved_revision_` (revision that matches it; later revisions
show an asterisk), `docx_note_` (status text), `docx_directory_` (last folder) and
`save_item_`, a borrowed pointer into the menu array found after all items were added
(item indices shift while submenus grow). The implementation is docx_actions.cpp; the
declaration of `utf8_path` lives here and is defined in main.cpp.

## D2 correctness increment

The remembered DOCX path is valid only within the current document generation. A replacement notification clears it, including replacement Undo/Redo. It is not independently restored from application history or inferred from labels.

docx_test is exposed only in native-test paged-view builds; it is a synthetic qualification entry point, not a document operation or public widget API.

## Formatting-mark preference (2026-12-08)

Application owns a bool and toggle_formatting_marks command for its coordinated windows. The writer API remains per-view; Typelior chooses to apply the preference to all current and subsequently opened shared views. This is UI state, separate from document snapshots/history.

## Hyperlink workflows (2026-12-09)

Private application methods own the native link draft, removal, URI activation policy and per-view generic content handlers. The writer holds callbacks borrowing this Application, which outlives its owned views. Test-only modal probes stay behind the existing capture build definition.


## Single-level lists (2026-12-09)

The paged host declares numbering_command plus a test-owned native probe. Commands are the shared ribbon/menu authority; semantic definitions stay in Turjan, and chapter numbering is deferred.


## Explicit ligature policy (2026-12-09)

The test-only paged Application declares test_ligatures so the actual modal workflow is tested in the existing isolated DOCX wrapper. No production widget or source ownership is added to Application.


Declare the host-owned local content-control value dialog and its test-only native workflow hook. The engine owns value validation/history; the adapter remains generic.


## Immediate input refinement (SDK 0.41)

The test-build-only typing_probe method exercises native owned text input through
the real application, including ribbon/status/style dock and isolated recovery.
It requires explicit input/output paths and changes no existing user files.


## Avoid duplicate inline chrome work

Controlled inline notification advances unchanged style-use metadata and updates
the dirty title immediately. The originating view then reports its settled caret.
For a collapsed selection with unchanged view, paragraph, insertion character style
and Undo/Redo availability, the existing chrome remains correct and the normal
250-ms poll updates cosmetic revision/recovery text. Formatting/selection boundaries,
first Undo/Redo state changes, general commands and view switches refresh fully.
Document revisions, geometry, paint and recovery requests remain immediate. This
avoids two complete ribbon/status updates and unnecessary status-bar damage per key.

The test-only split_probe uses an explicit read-only input and fresh isolated
recovery directory. It measures the real split modal OK callback through current
layout/painting at three table positions, followed by cold geometry and Undo
checks; no desktop input, clipboard or user preferences are accessed.

## Table design ribbon

The host owns the last border scope, explicit removal flag, line/weight/color
controls and last shading color. These are transient drawing choices, not shadow
document state. apply_table_borders and apply_table_shading target the active
view's structural range/current cell in one revision-checked engine command.
Readonly/body contexts disable the controls and cannot mutate through callbacks.

## Modeless table formatting UI
The application owns one generic ModelessPopup and a tracked borrowed source view, opening revision and structural range. Stable children reuse shared font/size/palette components and existing Command values. Every action validates the same source/range before execution; periodic UI refresh dismisses obsolete context. Native owner closure and general outside/Escape dismissal belong to fltk-utils.
