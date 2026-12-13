# Application startup and production coordination

main.cpp owns startup, normal lifecycle, ribbon/menu command wiring, status,
font/resource policy and recovery coordination. Application's concrete ownership
declaration is in application.h. The large run_smoke and isolated recovery_test
implementations are under tests/; this file no longer mixes their bodies with
normal workflows. run uses the constructor's smoke_ mode as its sole authority.

Normal startup opens the host's automatic recovery and per-monitor UI preferences;
explicit test modes use synthetic content/paths and never fall back to those files.
Normal run shows/restores the window and enters FLTK. Accepted close flushes host
recovery before saving placement/hiding; failures keep the window open. The
destructor cancels timers and borrowed dock callbacks before members are destroyed.

The engine Document is the canonical authority. Main-window/shared-window views
retain independent selection/scroll/zoom/typing state over that same document.
Application callbacks translate UI policy into existing TextEditor/Document edits;
validation/resource resolution occurs on private candidates before publication.
Character and paragraph scopes are rejected if combined in one legacy carrier.
Paragraph targets remain half-open and story-local, never flattened across tables.

font_dialog and paragraph_dialog build private property drafts, call the respective
host editors, and route only the accepted group. Font forwards canonical character
properties; Paragraph forwards alignment/indents/tabs/page-break/line spacing.
Empty/mixed fields preserve individual targets; styles use actual optional
inheritance. All publication/history stays in Turjan, never in the preview widgets.

Style gallery/pane actions use stable keys. Deferred dispatch avoids destroying
widgets or metadata while native menus retain them. Theme/translation/status/poll
refresh copied labels and transient controls without authoring document properties.
Font discovery belongs to the host catalog; renderer geometry uses retained exact
font resources. Raw child pointers are borrowed from FLTK-owned groups.

Application::changed observes published snapshots/ranges and contains optional
status allocation failures. Layout workers and recovery workers consume immutable
state independently. Only the owner thread edits or calls GUI methods. New font
bindings invalidate layout through the shared session, not through independent
widget measurement. Normal Escape ignores cancelled-close reasons; dialog/menu
cancellation retains native behavior.

The diagnostic CLI remains linked into qualified builds; source separation is not
a new public controller framework. Remaining command-carrier cleanup, incremental
engine layout and other limitations are in [architecture](../docs/ARCHITECTURE.md).
See [ownership](application.h.design.md),
[UI fixtures](../tests/ui/application_smoke.cpp.design.md),
[recovery probe](../tests/recovery/application_probe.cpp.design.md),
[paragraph editor](paragraph_properties.cpp.design.md) and [host recovery](../docs/RECOVERY.md).

## Built-in language selection

Ordinary startup restores en/nl from the host preference (first-use nl); smoke starts
in English without reading preferences. Native View/Language callbacks call language,
which chooses Presentation's built-in catalog, saves only host preferences, reloads
chrome and refreshes status. Original labels/tooltips/menu IDs are retained so repeated
switches are reversible. Native menus keep indexes/callbacks. Font chooser captions,
style pane and built-in gallery captions also refresh; authored content and identities
remain unchanged. See [translation contract](../docs/TRANSLATION.md).

Gallery/status captions use key-aware style captions. Retranslation invalidates
only gallery presentation metadata, so existing custom gallery entries also reload;
canonical definitions, fonts and document layout remain the same.

## Paragraph pagination (2026-12-03)

Paragraph dialog drafts and accepted patches carry the three pagination flags. Updating a style from selection also copies line spacing and all flow flags instead of discarding them. Existing one-command history/recovery and private Cancel behavior remain.

## Canonical ribbon previews (2026-12-03)

Ribbon GalleryItem images now use the same resource-only StylePreview renderer as
the styles table. Resolved definitions, translated captions, tile dimensions and
monitor density key each cached image. Base-style changes, rename and history
invalidate affected previews; ordinary typing retains the same image resource.
The existing flat list-row image API draws the formatted style name, instead of
an AaBbCc approximation restricted to native generic fonts/size. Captions remain
available for accessibility and as a rendering-failure fallback. Application owns
RGB resources and detaches borrowed widget images before releasing them.
No fltk-ribbon API or document/storage format changes are needed.

## Preferred table widths (2026-12-04)

The contextual Size group offers Automatic widths. execute resolves the active
cell owner and calls the public paged-view setter with an empty vector, restoring
canonical automatic mode in one Undo entry. Body context rejects. Actual drag
behavior belongs to the reusable fltk-writer canvas, not the host controller.

## Structural tables (2026-12-04)

Table tools select cell/row/column/whole table and offer Properties/Distribute/Automatic widths. Context hooks are installed for the main and shared views. format_targets routes paragraph alignment, indentation, presets, named styles and style-pane state across every selected cell; character preflight mirrors the structural selection before validation. Multi-band mutations remain engine transactions. No merge/split command is exposed yet.

Distribution requires current published geometry; while layout is pending it
returns without dereferencing stale/missing cell boxes or authoring a revision.

## B.1 spanning cells (2026-12-04)

Table tools add a Merge group. Count unique owners in the closed rectangle to enable Merge for multiple owners and Split for one. Merge privately preflights canonical layout before forwarding one edit. Font preflight resolves span owners via table_cell_at. Distribution materializes unit widths even when visible cells span columns.

## B.2 (2026-12-04)

Compose native Table tools Structure buttons. Status computes split/join eligibility from current canonical owner/selected row and readonly state. execute preflights a private Document/layout, then invokes one reusable view command. Failure leaves the shared document/history unchanged.

## Compact table layout ribbon (2026-12-04)

Replace manually positioned text-only Table tools groups with existing automatic
ribbon columns. Table has a large selection SplitButton and Properties action;
Insert provides two rows of directional row/column insertion; Delete gives explicit
row/column/table scope; Merge and split combines a large merge action and three
smaller split/join actions; Column size contains distribution/automatic widths.

All actions reuse Fl_Css_Widget<SvgButton>, the existing icon/theme binding list,
Column/SplitButton and native menu callbacks. Selection primary selects the whole
table; arrow offers cell/row/column/table scope. The native menu item index maps to
the existing Command enum; no parallel command state. Shared fltk-ribbon handles
compact groups and keyboard/overflow; common appearance remains fltk-css. Group
collapse priorities retain Table longest. Compact captions and explicit tooltips
are translated through the existing retained label/menu registration.

No engine, persistence, reusable widget class or library styling is changed. The
native smoke tests retain insertion/deletion/history/context workflows and check
selection menu scope mapping; captures inspect English/Dutch, light/dark and narrow
ribbon layouts. Full physical input/DPI/platform qualification remains separate.

Small table actions use native label_image_spacing(4) for a visible icon/text gap;
large stacked controls retain their existing height/spacing. This configures native
content layout and introduces no application CSS or custom renderer.

## Word reference refinement (2026-12-04)

Supersede ADR 071 composition with the supplied Word layout reference: small left-aligned Select/Properties; a large menu-only Delete, large upper-row insertion and three small directional insertions in Rows and columns; three small Merge rows; current supported Cell size actions. The selection strip keeps its arrow near the caption instead of at the wide group edge. Select/Delete primary clicks only open the native menu. Join remains under the split-table arrow and in context menus; its arrow state is independent of disabled first-row split. No drawing/gridline/row-height/alignment placeholder actions are exposed before engine support. Existing shared columns, SVG buttons and split controls own layout/rendering/style; the host supplies composition and callbacks.

## Vertical cell alignment (2026-12-04)

The contextual Alignment group exposes translated Top/Middle/Bottom SVG toggles. Status derives uniform/mixed state from TextEditor, disables mutation outside cells/read-only, and dispatches the reusable writer command.

## Row heights (2026-12-04)

Add a translated row-height action to Cell size, reusing native SVG controls. It opens the existing private table dialog directly on Row and disables mutation outside cells/read-only.

## Table sections 1.2/1.3: sizing and cell geometry

Expose native AutoFit menu, equal-row and cell-property actions using shared ribbon/SVG controls. Host dispatches reusable writer commands and resolves current physical fixed/distributed widths; readonly/current geometry gate editing.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../docs/ROADMAP.md#tables-table-editing-plan).


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Header rows ribbon action uses a shared themed SVGButton and existing Row dialog command routing/read-only checks.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Ribbon uses existing SplitButton with shared SizeMenu. Language updates further caption. Insertion privately preflights layout and readonly/scoped deletion control state is explicit.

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

Table appearance flags use ordinary FLTK checkboxes wrapped by the shared CSS
template; CSS 0.3.5 retains their native small indicator rather than framing the
whole label as a push button. Ribbon CSS remains shared, not application-local.

## Final table menu consistency

The complete menubar now shares row/column counts and read-only/context availability with ribbon deletion. Captured final indices are stable; mode updates retain submenu/divider flags. Initial status applies after menu construction.

## DOCX menu items (2026-12-07)

The File menu starts with *Open DOCX...* (Ctrl+O), *Save* (Ctrl+S, inactive until a DOCX path is known) and *Save as DOCX...* (Ctrl+Shift+S), then *Quit*. They call the actions in docx_actions.cpp. The *Save* item pointer is captured after all menu items exist. `status()` appends the DOCX note and refreshes the title; `retranslate()` rebuilds the title through `update_title`. The last chooser folder is read from preferences at startup. The smoke run calls `test_docx_files` after the style pane stage.

## D2 correctness increment

The document observer handles Change::document_replaced for every input route. It forgets the DOCX path/saved revision/note and disables direct Save before refreshing title/status. Successful Open associates its new file after publication. Undo or Redo across Open therefore requires Save As; ordinary history navigation keeps the association. Widget/keyboard commands that bypass Application::execute use the same observer.

Native-test builds offer --docx-smoke before ordinary argument handling. It constructs Application(true), bundled fonts and synthetic content and runs only the DOCX workflow. Normal startup does not enter this test path.

## Mixed formatting targets

format_targets queries the engine's recursive paragraph targets for block or grid
selections, avoiding the text-only paragraph-range helper across tables. Table
context controls are unavailable for a mixed block selection; they must not treat
the range's nested endpoint as the sole selected table. Character formatting still
preflights the same range on a private candidate and commits once.

## Formatting marks end to end (2026-12-08)

The Home pilcrow button and View menu route to toggle_formatting_marks; Ctrl+Shift+8 is registered on the menu. The command updates the paged views, existing ribbon/menu checks and the formattingMarks preference, without editing the document. New shared windows inherit the flag. Smoke runs use isolated state and do not read/write the normal preference store. The paragraph dialog remains accessible through its launcher/menu.

## Contextual direct/style actions (2026-12-09)

Paragraph-dialog drafts read contextual_spacing from mixed state, write accepted patches and preserve it when updating a named style from selection. Paragraph-only command routing includes the new flag. Canonical engine layout determines spacing; the application does not compute neighbor gaps.

## Discoverable hyperlink actions (2026-12-09)

Insert/Hyperlink (Ctrl+K) and Remove hyperlink use the existing translated menu routing. New and current shared views receive content hooks through configure_table_context. Document state/undo remain canonical; URI launch is only an explicit application action.


## Single-level lists (2026-12-09)

Paragraph ribbon adds compact themed SVG bullet/numbering toggles. Format/Lists exposes remove/restart/continue; Ctrl+Shift+L and Ctrl+Shift+7 share the same command path. Status derives toggle state from canonical membership across the selected paragraph scope. Readonly disables modifications.


## Explicit ligature policy (2026-12-09)

format_values, Font draft construction and formatting commit include ligature mode in complete character patches. Direct selected-text formatting and named-style workflows share the existing command/Undo authority; optional keep never becomes an implicit off.


## Immediate input refinement (SDK 0.41)

Controlled inline notifications preserve cached style-usage counts by advancing
only the matching pane revision; selected formatting still refreshes. Ordinary
selection resolves its paragraph through the sealed engine index. Test builds
provide --typing-probe with an explicit read-only input and a required fresh output
directory; automatic recovery is confined to that directory, user preferences are
suppressed and the real host chrome/selection callbacks remain active.


## Avoid duplicate inline chrome work

Controlled inline notification advances unchanged style-use metadata and updates
the dirty title immediately. The originating view then reports its settled caret.
For a collapsed selection with unchanged view, paragraph, insertion character style
and Undo/Redo availability, the existing chrome remains correct and the normal
250-ms poll updates cosmetic revision/recovery text. Formatting/selection boundaries,
first Undo/Redo state changes, general commands and view switches refresh fully.
Document revisions, geometry, paint and recovery requests remain immediate. This
avoids two complete ribbon/status updates and unnecessary status-bar damage per key.

Test builds additionally expose --split-probe INPUT OUTPUT. Startup requires a
fresh output directory, uses system fonts and isolated smoke-mode recovery, then
calls the actual Application split command qualification. Normal startup is
unchanged. No private test input is selected implicitly.

## Direct table design commands

The Borders ribbon group contains shared CSS choices for line/weight, the reusable
color chooser for the pen and a split border action with explicit scope/removal
items. Its launcher retains the detailed Borders and shading dialog. The Shading
split action applies the last fill or opens the existing color palette. Header
row controls remain beside table style. All menus/captions join the existing
retranslation and command-enablement paths; ribbon CSS stays in shared libraries.

## Transient table toolbar lifetime
Destroy the host popup before application windows/controllers. The existing GUI polling callback also dismisses stale toolbar targets; no background worker touches widgets. Typelior continues to own formatting and structural commands, while generic modeless window behavior is supplied by fltk-utils.

The table ribbon exposes Cell margins... as the discoverable entry to the existing
Cell property tab; it does not introduce another dialog or command authority.
