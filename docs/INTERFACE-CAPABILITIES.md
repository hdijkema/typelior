# Insertion, formatting and contextual table tools

Date: 2026-11-30. Status: implementation direction and capability assessment,
not a claim that the planned controls or engine features are implemented.

## Product focus

The owner's scope refinement prioritizes writing, document structure, typography,
review and dependable publishing. Word references inform useful behavior; its
entire Insert menu is not a required feature checklist.

Native shape drawing, SmartArt, flowchart/diagram design, chart authoring and 3D/
presentation tools are outside the core product plan. They are not deferred core
milestones. Specialized external tools can produce illustrations for insertion.
Image/vector import is a document feature; reproducing the source editor is not.
SVG import/source preservation still needs its own bounded resource/render profile.

Text boxes remain in scope for captions, callouts and page composition, alongside
inline/floating illustrations, tables, fields and cross-references. Their purpose
is document layout, not a general drawing canvas. Equations can be assessed as a
separate optional writing/typography feature when a concrete need exists.

Import compatibility is a separate contract: excluding a native authoring feature
does not permit silent loss of existing content. Future DOCX profiles must explicitly
preserve unsupported source content where promised or report a limitation/loss.

Future specialized objects may be edited by separate open-source programs or
reusable components. An explicit double-click/Edit object may launch their editor
or open a compatible component in a subwindow. Retain both owned native data and
a renderable representation so the document remains viewable/printable without
that editor. The host applies validated results as one canonical undoable edit;
cancel/failure preserves the original and concurrent target changes require conflict
handling. This is an optional extension direction, not native diagram authoring in
the core or an implemented Word/OLE interface. See
[ADR-039](../../fltk-writer/docs/adr/039-hosted-object-editors.md).

The owner's Word screenshots establish the intended breadth: Insert, Table Design
and Table Layout need coherent commands, contextual tools, popups and property
editing. Exact Word appearance is a later visual pass. Reuse public behavior as a
reference; do not copy proprietary assets or implementation.

The existing engine is a usable foundation for continued interface development.
It is not yet a complete rich-document model. Build each next capability through
model/commands, layout/output and interface together rather than finish every
possible model feature before adding useful controls.

## Current model evidence

- [Paragraph](../../../turjan-docengine/include/turjan/document.h) stores UTF-8 text
  and one resolved ParagraphStyle. There are no mixed character-format runs yet.
- [CharacterStyle/ParagraphStyle](../../../turjan-docengine/include/turjan/style.h)
  provide whole-paragraph family, size, bold/italic and paragraph geometry. Named
  styles are copied resolved values, not a stylesheet with property inheritance.
- [Table](../../../turjan-docengine/include/turjan/structure.h) stores dimensions
  and row-major cell stories. Nested tables, insertion and atomic history work.
  The model lacks authored column widths, spans/merged cells, border/shading
  properties, vertical cell alignment and table-style definitions.
- ImageData owns pixels and recovery retains them. Image flow/painting/input,
  frame/note layout, headers/footers and inline field geometry remain incomplete.
- Ordinary TextRange selection stays in one story. Selecting complete rows,
  columns or tables needs a declared structural selection contract; do not flatten
  it into an invalid text range crossing cell stories.

## Command and property matrix

| Area from the reference | Existing usable foundation | Work before complete UI support |
| --- | --- | --- |
| Insert table grid and dimensions dialog | Atomic body/nested table insertion already works | Generic dimensions picker with highlight, keyboard and cancel/commit; reuse current insert command |
| Page break, blank page, cover page | Paragraph split and page-break-before property exist | Define insertion behavior at a caret, implement commands; cover pages additionally need reusable document content/templates |
| Pictures | Owned decoded pixels, anchors and recovery | Inline object model/flow, paint/PDF, file import and clipboard insertion; floating wrap afterward |
| Text boxes and placed illustrations | Anchored frame geometry and linked text-box stories | Document frame flow, selection/resize handles and wrapping; free-form shape drawing is outside core scope |
| Shapes, SmartArt, diagrams and chart authoring | No native authoring path planned | Use external tools and insert their illustrations; future import preservation/reporting is a separate declared compatibility contract |
| Hyperlinks | Stable text positions/bookmarks | Semantic target/range model, commands, painting and activation |
| Bookmarks and cross-references | Bookmark/REF/PAGEREF semantic core | Authoring dialogs, inline field placement, field update and visible error/result behavior |
| Header/footer/page numbers | PAGE/NUMPAGES semantic evaluation | Section/header/footer model and layout occurrences, inline fields and editing workflows |
| Comments/review | Stable range machinery | Persistent comments/authors/replies and tracked changes; range machinery alone is not review support |
| Symbols and equations | UTF-8 insertion with explicit font coverage | Symbol picker; equations require a separate semantic/typographic component decision |
| Font and character formatting | Home family/size/B/I controls and paragraph-level mixed state | Character runs, word-only selected-range formatting, typing attributes and underline/color/highlight |
| Paragraph/style formatting | Home alignment/indent controls, spacing/indent dialog and six copied presets/gallery | Linked style definitions/inheritance, next-style, lists and remaining paragraph controls |
| Select cell/row/column/table | Cell text and owning-table identity | Structural selection, highlighted geometry, navigation and command/copy/delete semantics |
| Insert/delete table rows and columns | Four insertion commands and whole-table deletion | Row/column deletion preserving nested ownership and exact undo |
| Merge/split cells; split table | Rectangular canonical membership and stable IDs | Explicit span/grid/content-preservation design and commands; layout/hit/selection/export must agree |
| Width/height, AutoFit, distribute | Derived equal columns and auto row height | Authored dimensions and sizing modes, minimum/exact row rules, measured layout and drag/numeric commands |
| Cell alignment, margins, text direction | Paragraph horizontal alignment; fixed derived padding | Per-cell vertical alignment/margins/direction properties and layout, not just button state |
| Borders, shading and table styles | One derived uniform grid | Authored border/shading/style properties and precedence, canonical RGB/PDF painting and style gallery |
| Header/total/first/last/banded options | No authored table-style roles | Persistent semantic/style flags and style resolution; document appearance is separate from UI CSS |
| Repeated headers, sorting, text conversion, formulas | Cell content graph | Pagination rules, explicit typed/value/conversion policies and atomic commands; qualify separately |

## Ownership of the implementation

**Turjan** owns authored properties, stable identities, commands, validation,
history, resolved document styles and canonical layout/output. New table styling
must survive recovery/undo and print in PDF, independent of UI theme.

**fltk-writer** owns transient view selection, geometry interaction, cursor/drag
behavior and editor input. A structural table selection may differ from TextRange;
the widget must still submit validated canonical commands rather than author a
parallel table model.

**fltk-ribbon and reusable FLTK controls** own presentation and interaction only:
dropdown/split-button composition, dimension-grid choice, galleries, color/line
choices and numeric controls. A new control's packaging/reuse decision must be
documented before implementation. Applications provide captions, icons and callbacks.
Reuse native FLTK and suitable existing open-source controls first.

**Typelior** defines Insert/Home/Table Design/Table Layout pages, maps controls to
commands, supplies translation/themes and refreshes enabled, checked and mixed
property state from the active view. The generic ribbon does not know document types.
The existing Table tools page can evolve into two contextual pages when their
actual commands/properties are ready. Do not add empty tabs that suggest support.

```mermaid
flowchart LR
    U[Popup / ribbon / direct manipulation] --> H[Typelior command binding]
    H --> C[Turjan validated atomic command]
    C --> S[Snapshot and exact history]
    S --> L[Canonical layout and RGB/PDF]
    S --> R[Recovery checkpoint]
    S --> V[Active-view property and mixed-state query]
    V --> U
```

## Next implementation packages

### 1. Useful insertion controls and consistent icons

- [ ] Provide a reusable table dimension-grid picker plus the existing numeric
  dialog. Highlight is transient preview; commit calls insert_table once. Escape,
  outside dismissal and focus loss cancel without changing document/history.
- [ ] Support keyboard dimension choice, Enter/Escape, clear dimension labels,
  light/dark contrast and narrow-window placement without stealing later typing.
- [x] Select a small coherent SVG subset for actual commands (fourteen pinned MIT
  Fluent icons are now verified/embedded; light/dark/narrow/panel captures inspected). Preferred candidate:
  [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons),
  whose [MIT license](https://github.com/microsoft/fluentui-system-icons/blob/main/LICENSE)
  and notices must accompany reused assets. Pin source revision/hashes, document
  any transformations, render through existing SvgButton and require no network
  access during normal build/use. Theme and disabled-state handling need visual QA.
- [ ] Define and connect page-break-at-caret insertion using existing primitives,
  with explicit split/style/caret/undo rules and body/cell context restrictions.

### 2. Normal text formatting through model and interface

- [ ] Add canonical character runs and selected-range format/typing-attribute
  commands, including split/join/replace/history and recovery compatibility.
- [ ] Make shaping, caret/selection and RGB/PDF honor mixed character formatting.
- [x] Add whole-paragraph family/size/B/I controls, mixed-property state, spacing/
  indent settings and six copied presets with a small gallery (initial Home slice).
- [ ] Upgrade these controls to character-run/word-only formatting and add underline/
  color/highlight. Preserve effective/mixed values for the finer selection scope.
- [ ] Add actual named-style definitions/inheritance, next-style rules and a richer
  linked-style gallery, plus lists and remaining paragraph controls.

### 3. Complete basic table editing before elaborate table style galleries

- [ ] Add structural cell/row/column/table selection and row/column deletion.
- [ ] Add authored column widths, cell margins and vertical alignment with numeric
  and direct-manipulation commands; maintain whole-row limits until split flow exists.
- [ ] Add borders/shading and table-style resolution, then the contextual Table
  Design gallery/flags. Add merges/splits through a separately reviewed span model.
- [ ] Add repeated headers/row splitting and independent screen/PDF fixtures.

### 4. Broader insertion and document structure

- [ ] Connect image resources to inline layout/painting and authoring input.
- [ ] Add visible hyperlinks/bookmarks/field workflows, sections/header/footer/page
  numbering, text boxes and review in bounded slices with model/output evidence.
- [ ] Support illustrations produced in external tools through a declared image/
  vector import profile, without introducing a diagram/chart editor.
- [ ] Assess equations as an optional semantic/typographic component with a Make
  or Reuse Open Source ADR when a concrete writing requirement is selected.

Packages may overlap where independent. The fine details of Word-like ribbon
painting remain a later visual pass; usable command composition and consistent
icons can improve now. This order does not mark unfinished roadmap phases complete.

## Acceptance for every feature

One shared command must work from ribbon, menu, shortcut or direct manipulation
where applicable. Verify context/disabled/mixed states, keyboard/focus, cancellation,
Unicode and theme/DPI behavior. Authored changes must preserve stable references,
shared-view correctness, atomic undo and compatible recovery. Changes affecting
document geometry/appearance also need canonical RGB/PDF and independent checks.
Treat old payloads deliberately: defaults, encoding/version changes and backward
reading need explicit decisions and fixtures; keeping SQLite alone is not a full
schema-compatibility proof. Mandatory tests use synthetic isolated data only.

## Ribbon foundation delivered (2026-11-30)

- [x] Use measured reusable columns for large and two/three-row native controls.
- [x] Provide separate main/menu split actions, gallery overflow, caption launcher
  and priority-based compact groups, retaining the actual controls/callbacks.
- [x] Reuse SVG rendering/CSS state adapters and fourteen pinned licensed icons.
- [x] Qualify source/installed contracts, actual compact-panel font changes/undo and
  visual light/dark/narrow/panel output with unchanged canonical PDF behavior.
- [ ] Add modeless outside-click group dismissal, key tips, richer preview tiles
  and broader accessibility/DPI qualification; current panels use Close/Escape.

This delivery does not add installed-font enumeration, mixed character runs, linked
style definitions or authored table column widths/resizing. Those model/interaction
packages remain open; native font/style choices still expose the existing catalog.

## Style gallery delivery (2026-11-30)

- [x] Replace command-button-looking style choices with flat typography samples,
  separate captions and themed hover/selected frames.
- [x] Replace the separate text dropdown with an expanding six-preset grid;
  fixed strip paging arrows, keyboard activation and outside/Escape cancellation.
- [x] Retain real item/command/state ownership and verify canonical Quote apply/undo
  plus light/dark cancel without revisions and nested compact-group interaction.
- [ ] Add linked style definitions, create/edit-style commands and optional live
  document hover previews after their model/workflow contracts are implemented.

Sample typography is an illustrative native UI preview, not an exact document-font
shaping proof. Existing whole-paragraph/preset semantics and font catalog remain.
