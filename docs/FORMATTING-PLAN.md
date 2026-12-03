# Formatting dialogs: delivery plan

Status: 2026-12-03. This is the detailed sub-plan for phase 4.1 of the
[writer roadmap](../../fltk-writer/roadmap.md). Word screenshots supplied by Hans
are the interaction/layout reference; matching labels alone is not functional parity.

## 1. Native appearance and Dutch operation

### 1.1 Consistent composition

- [x] Compact Font and Paragraph pages: 13px dialog text, 24px ordinary fields,
  22px effect rows, smaller margins and bounded previews.
- [x] Keep native Fl_Tabs/Fl_Choice/Fl_Input/Fl_Browser/Fl_Spinner behavior.
  Reuse independent font/color/tri-state controls rather than inventing replacements.
- [x] Correct inactive tabs in fltk-css: FLTK draws each inactive tab with its
  page's selection_color. Page chrome must not inherit the blue selection accent.
- [x] Native browser text uses resolved CSS fonts/sizes/colors as well as captions.
- [x] Redraw the amount caption's parent when switching line-spacing units; remove
  stale label pixels rather than drawing a shorter caption over them.
- [ ] Qualify keyboard/screen-reader behavior, focus order and full 100/125/150/200%
  dialog captures, including narrow screens and long localized text.
- [ ] Finish Word-like preview framing/sample typography and the common default-action
  appearance. This delivery does not claim Windows-native or pixel-identical controls.

### 1.2 Language

- [x] Ship a built-in UTF-8 Dutch catalog through the existing tr(...) boundary.
- [x] Choose English/Nederlands from View/Language (Beeld/Taal); remember the choice
  in host preferences. Ordinary first startup defaults to Dutch; smoke stays English.
- [x] Reload menus, ribbon labels/tooltips, font chooser captions, styles pane and
  status without changing document state, layout, selection or history.
- [x] Open Font/Paragraph/Tabs/style dialogs in the chosen language; pass the same
  translator to color pickers. Unknown messages fall back to their English IDs.
- [ ] Complete the translation audit for less common errors, separate shared-window
  captions, illustrative preview text and future commands. Native FLTK-owned alert
  button captions are not all routed through the application's translator yet.
- [ ] Add plural-aware messages and gettext catalog tooling when more languages or
  external translation editing justify it. Translator injection remains available.

## 2. Functional paragraph parity, engine first

### 2.1 Pagination rules (initial profile delivered)

- [x] Add canonical keep-with-next, keep-lines and widow/orphan properties, with
  optional style patches, inheritance, validation, atomic editing and Undo/Redo.
- [x] Define widow/orphan minimum lines and fallback behavior for paragraphs/chains
  taller than a page. An explicit page break wins; oversized content must still progress.
- [x] Implement pagination over shared line boxes, including chains, spacing,
  first-page/last-page edges, empty paragraphs, explicit breaks and table interactions.
- [x] Extend host checkpoint encoding conditionally; preserve historical payload
  readers and reject unsupported future payloads. SQLite schema is not the engine API.
- [x] Test core semantics, body/table geometry, caret/selection and screen/PDF output,
  then expose working tri-state controls in Text flow. Do not add inert checkboxes.
- [x] Compare seven synthetic reference cases with Word on a dedicated capture run.
- [ ] Extend qualification to glyph geometry/font resolution, contextual/complex
  paragraph/table layouts and full DOCX roundtrip.

### 2.2 Remaining paragraph and tabs behavior

- [ ] Contextual spacing (same-style paragraphs), mirrored indents and outline level;
  preserve absent/inherit versus explicit false/zero. Add navigation behavior with outline.
- [ ] Right/center/decimal/bar tab stops and leaders, in the engine and nested Tabs editor.
- [ ] Tie no-hyphenation and line-number suppression to actual implemented systems.
  Text-box wrapping is a separate context-specific object-layout feature.
- [ ] Implement document/template defaults with explicit scope and persistence before
  adding a functioning Set as default action. Keep document defaults separate from
  the private style draft's Use base formatting/Keep existing operation.

## 3. Complete character formatting and qualification

### 3.1 Font and advanced typography

- [x] Family/style/point-size lists, text/underline colors and underline samples;
  effects arranged in the requested three columns. Highlight stays on the ribbon.
- [x] Canonical scale/tracking/baseline raise/kerning and inherited tri-state effects.
- [ ] Qualify all effect combinations and exact underline semantics against Word,
  including mixed selections and explicit reset of inherited values.
- [ ] Bring advanced numeric controls/kerning interaction closer to Word while retaining
  the explicit distinction between inherited policy, font default and disabled kerning.
- [ ] Add real OpenType feature properties, shaping, DOCX mappings and tests before
  exposing ligature/figure/style-set/contextual-alternate controls.

### 3.2 Release evidence

- [x] Native CSS contracts for tab pages/browser text and native Font/Paragraph smoke
  in English/Dutch and both palettes; verify translated Cancel has no authored effects.
- [ ] Full visual matrix, accessibility and performance gates for large documents.
- [ ] Full DOCX roundtrip and Word reference qualification; existing engine fixtures
  establish our contract, not equivalence to every Word property.

Current ownership and limitations are in [ARCHITECTURE.md](ARCHITECTURE.md).
Concrete dialog behavior is documented beside
[Paragraph](../src/paragraph_properties.cpp.design.md),
[Font](../src/style_properties.cpp.design.md) and
[Presentation](../src/presentation.h.design.md).

The initial 2.1 profile uses a two-line widow/orphan minimum, intact outer table
rows and deterministic oversized-content fallback. Conditional payload v9 retains
legacy-only byte profiles. Full Word/table-row parity and incremental large-book
performance are not established. Remaining paragraph work is 2.2 contextual spacing, mirrored indents/outline
and richer tab stops; broader Word/typography qualification remains open. The
current table priority is recorded below.

## Current priority: ribbon and tables (2026-12-03)

- [x] Render ribbon style names from real resolved styles, including color/font/
  effects and inheritance/history updates; retain cached images during typing.
- [x] Reuse the canonical styles-table preview renderer and existing GalleryItem API.
- [ ] Complete general gallery/DPI/accessibility qualification.

The next functional priority is now the [table editing plan](TABLE-EDITING-PLAN.md).
Unfinished paragraph 2.2 and character work above remains open after this table slice.
