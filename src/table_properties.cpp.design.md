# table_properties.cpp

## Responsibility and boundaries

Compose Typelior's native table context menu and private property dialog. The
reusable gesture/selection/context contract belongs to fltk-writer; canonical
properties, ownership and layout belong to Turjan. This module adds no new widget
class or engine dependency on application UI/SQLite. Only paged builds compile it.

## Context flow and lifetime

`configure_table_context(view)` replaces the view hook with an Application-owned
GUI-thread callback. The callback makes the originating view active and composes
native `Fl_Menu_Button` entries with the current stylesheet. Menu argument values
are existing Application::Command IDs, shared with the ribbon. Right-click and
keyboard context entry use the same path. A widget tracker and immutable snapshot
comparison reject destroyed/stale sources after the menu unwinds. Collapsed-text
Copy/Cut selects the clicked cell first; structural ranges remain intact. Readonly
sources disable mutations. Captures must not outlive Application/view ownership.

## Property draft and commit

`table_properties_dialog` captures the current snapshot, cell owner and resolved
first-row widths. `properties` uses native FLTK Tabs/Choice/Check/Button/Input and
the existing Dialog/OptionalNumber composition. Parent windows own child widgets;
callback function objects live on the modal stack. The three functioning pages
are Table, Column and Alternative text. Row/Cell pages are deliberately pending.

Automatic widths remain an empty authored vector. A private vector stores resolved
or preferred twips. Total-width edits redistribute proportionally with cumulative
rounding to preserve the exact integer sum. Per-column edits can apply to selected
columns; distribution divides the same total including remainder twips. Display
uses two decimal centimetres without rewriting unchanged canonical widths.
Alignment selects left/center/right; left indent applies only to left alignment.
Metadata stays UTF-8. Checkbox/choice callbacks only alter this private draft.

OK validates widths/metadata and lays out an isolated checkpoint document before
accepting. Errors leave the dialog editable. The host then assigns widths and
properties in one expected-revision edit; Cancel writes nothing. Snapshot/history
remain the shared authority. No floating placement, cell margins, row sizing,
headers, border/shading, DOCX mapping or tagged-PDF/UIA behavior is claimed.

## Verification

`tests/ui/table_selection.cpp` drives the real menu and all three modal pages,
checks exact physical width/metadata and one-command Undo, and verifies Cancel.
Headless/model/recovery/layout suites qualify the canonical data and persistence.
See [the remaining table plan](../docs/TABLE-EDITING-PLAN.md).

## Shared menu correction (2026-12-04)

Popup coordinates must remain relative to the window receiving the triggering
event. Fl_Menu_Item::popup performs its own screen conversion; adding x_root/y_root
here doubled the window displacement. Mouse input uses the exact click point;
Menu/Shift-F10 uses the view's caret anchor. Native monitor-edge fitting remains
FLTK's responsibility. The stylesheet still supplies library menu padding/font/
palette after population; generic spacing comes from the standard base theme.

## B.1 spanning cells (2026-12-04)

The context menu includes selection-aware Merge/Split entries. Existing native OptionalNumber/Dialog controls collect split dimensions; invalid shared-grid refinement or layout remains private, Cancel authors nothing and OK commits once against the captured revision. Table/column properties resolve unit widths via the engine rather than assuming visible one-column cells.

## B.2 (2026-12-04)

The existing replaceable table context menu includes Split table/Join next table. Enabled state uses canonical queries and readonly input policy; the native popup still anchors at cursor/caret and inherits shared CSS.

## Vertical cell alignment (2026-12-04)

The native Cell property page edits a private optional vertical-alignment draft. A mixed selection starts with no radio selected; unchanged mixed scope preserves each cell. Selected root IDs are captured before showing the dialog. Canonical preflight and expected-revision commit combine table/column/cell changes into one Undo; Cancel publishes nothing. Context radio entries use the same commands and native cursor anchor. Existing SvgButton/CSS owns paint, no host-specific widget or CSS is introduced.

The Cell page uses actual native radio types; shared fltk-css 0.3.4 exposes their
checked value and a persistent selected background in every standard theme.

## Row heights (2026-12-04)

Add a native Row page with row selector, auto/at-least/exact rule, centimetre optional number and selected-row scope. Callbacks change only private row drafts; plain OK preserves mixed row values. Exact clipping is explained in the page. Preflight lays out a private candidate before one revision-checked commit combining width/table/row/cell properties. Cancel publishes nothing. A caret seeds the actual row/column and span instead of row zero.

Explicit selected-row scope changes apply the current private height to that scope;
plain OK without editing does not homogenize a mixed selection.

When native row controls change enabled state, reapply their existing shared stylesheet to refresh ordinary child input colors. No application CSS or new widget is introduced.

## Table sections 1.2/1.3: sizing and cell geometry

Private table draft supports cm/percent preferred width and RTL order; Cell page has four independently optional margin fields. Empty/mixed sides preserve each selected owner. Canonical preflight and one revision-checked commit combine width/row/table/cell changes; no new widget or application CSS.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Header count uses existing OptionalNumber on the private Row draft. Validate integral prefix, preflight layout and commit it alongside other draft values as one revision-checked edit.

See engine docs/TABLE-HEADERS.md and Typelior docs/TABLE-EDITING-PLAN.md for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Keep-together checkbox participates in the existing private draft and one expected-revision edit. Destructive context labels state selected counts and distinguish deleting topology from clearing content.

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

Parent submenu rows also get appropriate SVGs, keeping the caption column
aligned. Cut/Copy/Paste retain native Ctrl+X/C/V display and dispatch metadata.

## Simple row continuation increment (2026-12-05)

The Row page owns the translated split checkbox and private complete row-height draft. Its callback changes only split permission in the explicit row scope; height changes preserve individual split flags. Accept runs full private layout preflight before one expected-revision edit. Cancel/error remains inert; exact or unsupported flow remains intact.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

## Nested continuation increment (2026-12-06)

The Row split tooltip describes whole nested row-group support and retains the exact/vertically merged outer row limits. No widget or property was added.

## Connected span increment (2026-12-06)

Row split help now explains that every logical row connected by a merged owner must opt in. Exact rows remain intact; no property/widget was added.

## Fragment alignment increment (2026-12-06)

Row split help explains vertical alignment per physical fragment instead of limiting horizontal flow to top alignment. Existing Cell controls remain authoritative.
