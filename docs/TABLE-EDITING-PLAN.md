# Table editing plan

Priority updated 2026-12-03: correct ribbon style previews, then improve practical
table editing. Checkboxes describe delivered behavior; unchecked items remain open.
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
- [ ] Add structural row/column/table selections and contextual commands, with a
  clear distinction between deleting text and deleting table structure.

### 1.2 Column widths and resizing (next)

- [ ] Canonical width/constraint model, validation, inherited/default behavior and
  conditional compatible recovery; keep engine dimensions independent of pixels.
- [ ] Use the same widths in recursive layout, hit testing, caret/selection and PDF.
- [ ] Drag visible separators with resize cursor/live feedback; commit one Undo
  operation at release and cancel without mutation on Escape.
- [ ] Add precise numeric widths/distribute commands, narrow/nested tables and
  multi-view/recovery regression checks before claiming the resizing profile done.

### 1.3 Richer structure

- [ ] Merge/split cells with explicit topology, content order and Undo contracts.
- [ ] Cell alignment/padding, borders/shading and useful table style presets.
- [ ] Keyboard and pointer selection tests across cells, including nested tables.

## 2. Usable table tools

### 2.1 Discoverable commands

- [x] Contextual Table tools with insert/delete band commands and Dutch labels.
- [ ] Compact insertion size grid, numeric dimensions and clear destructive scope.
- [ ] Table context menu, selection-dependent state and consistent SVG icons.
- [ ] Properties UI for implemented widths/alignment/padding/borders only.

### 2.2 Visual/input qualification

- [ ] Qualify light/dark, localized labels, 100/125/150/200% DPI, narrow screens,
  physical mouse/keyboard/focus and accessibility. Synthetic callbacks are a
  useful regression boundary, not a substitute for these checks.

## 3. Professional pagination and interoperability

### 3.1 Layout and files

- [ ] Split rows across pages, repeat header rows and combine paragraph flow rules
  with cell/row constraints. Current outer rows stay intact; oversized rows reject.
- [ ] DOCX import/export and reference campaigns against Word for supported table
  cases, including widths, nested/merged cells and page boundaries.

### 3.2 Performance and durability

- [ ] Large-table edits/scrolling, bounded caches and measured incremental layout.
- [ ] Fuzz invalid topology/recovery inputs and sustained multi-window history tests.

Implementation ownership: Turjan owns table topology, deletion/history and layout;
fltk-writer exposes reusable view commands; Typelior owns menus/ribbon and recovery.
No database or GUI dependency enters the engine. Deletion adds no persisted fields.
See [architecture](ARCHITECTURE.md), [qualification](QUALITY.md) and
[decision](../../fltk-writer/docs/adr/065-table-band-deletion-and-ribbon-previews.md).
