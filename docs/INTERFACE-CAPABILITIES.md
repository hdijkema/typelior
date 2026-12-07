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
  with resolved paragraph defaults and sparse mixed character-format spans.
- [CharacterStyle/ParagraphStyle](../../../turjan-docengine/include/turjan/style.h)
  provide selected-character family/size/B/I, view-local typing attributes and
  paragraph geometry. Named
  paragraph definitions now inherit optional properties through a base style;
  paragraph usages retain resolved caches and direct group/span overrides.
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
| Font and character formatting | Home family/size/B/I over selected letters/words or view-local typing; effective/mixed state, body/cell shaping and recovery | Installed-font browsing, underline/color/highlight and paragraph-mark formatting |
| Paragraph/style formatting | Alignment/indent dialog, six default-key gallery styles and managed inherited paragraph definitions/next-style | Named character/list styles, full direct-property precedence and remaining rich properties |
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

- [x] Add canonical character runs and selected-range format/typing-attribute
  commands, including split/join/replace/history and recovery compatibility.
- [x] Make shaping, caret/selection and RGB/PDF honor mixed character formatting.
- [x] Add whole-paragraph family/size/B/I controls, mixed-property state, spacing/
  indent settings and six copied presets with a small gallery (initial Home slice).
- [x] Upgrade font/size/B/I controls to selected-character/word formatting, retaining
  effective/mixed state and local future-typing attributes.
- [ ] Add underline/color/highlight and qualify their canonical output and recovery.
- [x] Add managed paragraph definitions/inheritance and next-style rules.
- [ ] Add named character/list styles, dynamic custom gallery membership and
  remaining paragraph properties with full direct-property precedence.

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

That ribbon delivery did not change the document model. Selected characters are
now delivered below; paragraph definitions are also implemented. Installed-font
enumeration and authored table column widths/resizing remain open. Those model/interaction
packages remain open; native font/style choices still expose the existing catalog.

## Style gallery delivery (2026-11-30)

- [x] Replace command-button-looking style choices with flat typography samples,
  separate captions and themed hover/selected frames.
- [x] Replace the separate text dropdown with an expanding six-preset grid;
  fixed strip paging arrows, keyboard activation and outside/Escape cancellation.
- [x] Retain real item/command/state ownership and verify canonical Quote apply/undo
  plus light/dark cancel without revisions and nested compact-group interaction.
- [x] Add paragraph definitions and create/edit/remove/apply commands through the manager.
- [ ] Add dynamic custom gallery membership and live document hover previews.

Sample typography is an illustrative native UI preview, not an exact document-font
shaping proof. Gallery items remain paragraph presets over the same font catalog;
font controls now have selected-character scope as described below.

## Selected character formatting delivered (2026-11-30)

- [x] Add canonical sparse family/size/B/I spans, same-story selected-grapheme
  commands, per-window typing attributes and edit/history/Unicode/cell maps.
- [x] Route existing font/size/B/I controls to selected letters/words or future
  typing, retaining mixed values and separate paragraph/layout/preset policy.
- [x] Shape actual per-run faces/sizes and use them in body/cell geometry and RGB/
  PDF, with independent font/point-size/Unicode/raster checks and native repaint.
- [x] Preserve v1/v2 backward reading and frozen unstyled bytes; add v3 only for
  new spans, retaining image resources and explicit import validation.
- [ ] Add installed-font selection, underline/color/highlight, linked definitions,
  paragraph-mark formatting, advanced typing caret geometry and style editing.

Current spans contain full resolved values, not per-property cascading overrides.
Joining-script context across different style runs remains unqualified. Existing
same-story/intervening-table selection restrictions remain; no Word parity claim.

## Managed paragraph definitions delivered (2026-11-30)

- [x] Store stable named definitions with optional per-property base inheritance,
  validated references/cycles and actual linked paragraph usages.
- [x] Create/rename/edit/remove/apply from a private native dialog, preserving
  cancellation, atomic undo, explicit boundaries, body/cell updates and next on Enter.
- [x] Persist optional definitions/links in v4 with legacy v1-v3 backward reading.
- [ ] Add named character/list styles, per-property direct precedence, dynamic
  custom gallery membership, templates and remaining rich properties.

[The style map](STYLE-CAPABILITIES.md) classifies all supplied Word options and their
engine versus host responsibility, including language/proofing, line/pagination
rules, borders/shading, list definitions, frames, tabs/leaders and shortcuts.

## Installed fonts and style composition delivered (2026-12-01)

- [x] Full Windows family catalog in Home and both style font selectors, lazy exact
  face loading and actual selected-character/caret resource preparation.
- [x] Direct Modify-style font/size/B/I, SVG alignment/indent and spacing controls.
- [x] Canonical contextual main preview, actual Font sample and resolved summary.
- [ ] Underline/color/effects, named character styles, custom gallery flags,
  templates, richer paragraph properties and full Word precedence remain open.

The [font boundary](FONTS.md) describes supported faces and failures. The catalog
contains 281 bundled/OS families on the qualified Windows machine; that count is
not a portable constant. Gallery thumbnail typography is still native illustrative
UI. The style dialog previews now use actual engine resources and geometry.

## Searchable font-family control (2026-12-01)

- [x] Editable known-family input, Unicode substring search and alphabetic dropdown.
- [x] Visible per-face name previews in the actual engine, clipped native scrolling,
  shared session recent fonts, light/dark palette and keyboard confirmation/cancel.
- [x] Use the independent FLTK-only widget in Home and both style editors; ensure
  browsing/nested cancellation leaves document/font generation unchanged.
- [ ] Add font-theme/document groups and separately qualify accessibility, physical
  IME/native input details and non-Windows platforms.

Anathrion's [interactive marker/menu contract](../../fltk-writer/docs/HOST-EXTENSIONS.md)
is recorded separately and remains unimplemented; these picker changes add no
Typelior-only dependency to the editor widget.

## Theme-consistent feedback (2026-12-01)

- [x] Use native-scheme choice arrows; lists get an arrow cursor and separate,
  palette-derived row hover while search retains its insertion cursor.
- [x] Replace Paragraph/Styles caption-corner labels with the same reusable settings
  launcher and reduce section captions to about 80% of their former size.

The font-size field is still Fl_Input_Choice, with its native scheme-dependent
choice indicator. These UI refinements add no authored property or format change.

## Compact working Font group (2026-12-01)

- [x] Flat native boxes/light-dark CSS; 130-pixel expanded ribbon, aligned captions
  and smaller composed fields/buttons.
- [x] B/I/U, underline variants, strike, sub/super, color/highlight split controls,
  custom/automatic/none choices and last-color indication.
- [x] Selection-only Unicode simple case, clear direct formatting and private
  Font dialog shared with style editing, with actual OK/Cancel semantics.
- [x] Canonical editing/history, RGB/PDF and bounded appearance recovery.
- [ ] Advanced Word effects/menus, full Unicode/locale casing, font-specific
  script/kerning policies and dialog/accessibility/shortcut parity.

See [style detail](STYLE-CAPABILITIES.md). Native interaction remains in FLTK;
UI CSS never authors document typography.

## Consistent Font dropdowns

- One compound-field frame for family and size, matching native arrow dimensions.
- Native command menus share ribbon CSS and clear their pressed state after cancel.
- Aa has separate label/arrow space; without selected text it is intentionally disabled.
- Group captions are centered and painted once inside their own band.

No engine, checkpoint or SQLite format change accompanies this refinement.

## Palettes and grouped Font dialog

Highlight has a compact visual grid; text color has palette/shade/standard rows,
automatic and More colors. The separate editor has Standard/Custom tabs, exact
0-255 RGB, hex and New/Current samples. Its free plane puts white at top-left and
black along the bottom, with edge snapping and a separate hue bar. High contrast
uses explicit document colors; this is not full accessibility qualification.

Font settings are grouped with native captions/rules and a centered larger sample;
the same palettes are available beside private color fields. Ribbon captions use
90% size and meet the launcher's bottom stroke. These are native FLTK compositions.
Advanced Word effects and book tracking/scale/kerning authoring are not delivered
by this UI work; the current canonical RGB/automatic model and file format remain.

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

## Paragraph reference increment

- [x] Shared two-tab direct/style composition, cm indents and point spacing.
- [x] Native repeat controls with blank/zero, decimal comma and unedited precision.
- [x] Functional six-choice line spacing, inheritance/history/recovery and preview.
- [ ] Keep/widow, outline, mirrored/contextual spacing and richer tabs/frames.

The application still distinguishes illustrative style preview from actual document
geometry. See [current architecture](ARCHITECTURE.md) and the shared roadmap.


## Table sizing/appearance increment (2026-12-04)

Table tools provide row/corner guide resizing, row/column distribution, content/
window/fixed sizing, numeric cm/percent table widths, RTL grid order and independent
cell margins. Table design opens Borders and shading with scope/line/width/color,
cell fill/pattern and five native presets/appearance flags. Reusable color chooser,
optional numbers, CSS and original theme-aware SVGs supply the native controls.
Private draft preview/Cancel and one revision-checked Undo on OK remain mandatory.

This increment does not complete the entire table roadmap: vertical cell text,
repeated headers/split rows/floating flow and full physical table-input/DPI/Word
qualification remain open in [table chapter](ROADMAP.md#tables-table-editing-plan). RTL grid order is distinct from
cell text orientation. The preview is an illustrative canonical 3x3 sample.


## Cell text orientation (2026-12-05)

Cell properties now offers Horizontal / Rotate 90 / Rotate 270 and Keep existing
for mixed selections. Screen/PDF, caret/selection/hit, physical arrow navigation,
context/reveal and auto-fit consume canonical quarter-turn geometry. Nested tables
retain independent direction. Private drafts, Cancel, readonly and one Undo remain.
This closes the native text-orientation item; professional row flow and broader
physical/DPI/Word qualification are still open in [table chapter](ROADMAP.md#tables-table-editing-plan).


## Table flow and command delivery (2026-12-05)

Table properties offers keep-together-if-possible; repeat count remains on Row.
Insert/Table opens a shared 10x8 rectangle picker with exact 1..64 counts behind
its further action (available width is preflighted). Table layout and Table design
are distinct contextual pages. Design exposes current presets/appearance flags;
context and deletion menus retain native CSS spacing, SVGs, shortcuts and selected
counts. Defaults/recovery compatibility remain engine-owned and host-persisted.
See [table chapter](ROADMAP.md#tables-table-editing-plan) and QUALITY.md for precise evidence and remaining row
fragment, full input/DPI, floating toolbar, live-preview and accessibility limits.
