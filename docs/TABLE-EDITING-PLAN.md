# Table editing plan

Priority updated 2026-12-04: full professional table functionality, delivered in
qualified increments. The earlier ribbon correction is complete. Checkboxes describe delivered behavior; unchecked items remain open.
The existing canonical rectangular/nested table model is the starting point.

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
- [ ] Complete remaining row/cell properties and professional flow behavior.
- [ ] Extend nested separator interaction, full DPI/physical-input, sustained
  multi-view and large-table performance qualification.

### 1.3 Complete grid and structure

- [x] Select cells/rows/columns/tables, including rectangular multi-cell selection,
  nested ownership and clear text-delete versus structure-delete commands.
- [ ] Merge selected cells horizontally/vertically; retain ordered content and
  nested objects, define spans and restore exact ownership/selection on Undo.
- [ ] Split a cell into rows/columns, including previously merged cells; validate
  grid coverage and content distribution instead of merely drawing extra borders.
- [ ] Split a table at a row and join adjacent tables, preserving stable references,
  widths/header semantics and a clear intervening-paragraph/history contract.
- [x] Insert next to selected edges and delete multiple selected rectangular bands in one edit.
- [ ] Extend band commands consistently to future merged/spanning cells.
- [ ] Resize rows and the whole table; auto/minimum/exact height and width rules,
  automatic content/window sizing, and equal row/column distribution.
- [x] Preferred physical widths, in-flow alignment/indent and table/column scope.
- [ ] Relative width units, layout direction and remaining row/cell properties.
- [ ] Cell vertical alignment, independent margins/padding, text direction and
  paragraph formatting without conflating cell and paragraph properties.
- [ ] Per-edge border style/thickness/color, outside/inside edges and deterministic
  shared-edge resolution in both screen and PDF output.
- [ ] Cell background color and patterned shading (foreground/background), theme
  handling and useful table style presets with explicit overrides.
- [x] Headless nested/independent selection and native row/column/corner gutters,
  keyboard context, menu Cancel and private property-draft/history checks.
- [ ] Full nested physical drag/keyboard selection, DPI and multi-window stress campaign.

## 2. Usable table tools

### 2.1 Discoverable commands

- [x] Contextual Table tools with insert/delete band commands and Dutch labels.
- [ ] Compact insertion size grid, numeric dimensions and clear destructive scope.
- [x] Replaceable table context menu, selection-aware commands and readonly state.
- [ ] Consistent context SVG icons and floating formatting toolbar.
- [x] Table/Column/Alternative-text pages with native controls, private drafts,
  canonical geometry validation, Cancel and one Undo on OK.
- [ ] Row/Cell pages, live visual preview and complete accessible properties/output.
- [ ] Contextual table design/layout ribbon groups for borders, shading, headers,
  alignment and structural commands. Only expose functioning engine features.
- [ ] Shared color chooser, consistent SVG icons, tooltips and Dutch translations.
- [x] Numeric centimetre table/column controls and keyboard-operable width alternatives.
- [ ] Additional unit choices and row/cell dimensions.

### 2.2 Visual/input qualification

- [ ] Qualify light/dark, localized labels, 100/125/150/200% DPI, narrow screens,
  physical mouse/keyboard/focus and accessibility. Synthetic callbacks are a
  useful regression boundary, not a substitute for these checks.

## 3. Professional pagination and interoperability

### 3.1 Layout and files

- [ ] Repeat one or more leading header rows on following pages, preserving one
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

Next implementation: introduce canonical cell spans and coverage validation,
then merge/split transactions preserving owned content, references and selection.
Only after those contracts pass model/history/recovery/layout tests should their
menus/ribbon entries be exposed. Merge/split are not implemented by this increment.

Menu consistency correction (2026-12-04): use shared fltk-css standard themes
including shared ribbon roles (no Typelior CSS overlay), preserve the native
click/caret anchor, and supply
the Dutch distribution caption. Native regression checks cover nonzero window
origins and both mouse/keyboard paths in light/dark. This does not mark the full
DPI/physical-input matrix or Word-level table editing complete.
