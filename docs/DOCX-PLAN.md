# DOCX support plan

Updated 2026-12-07. Turjan++ SDK 0.20.1, fltk-writer 0.1.14, Typelior development
preview. This plan orders the work from "a useful strict subset" to "documents from
Word open and save without surprises". Checkboxes describe delivered behavior;
unchecked items are open. It does not claim general Word compatibility, and no
percentage of "DOCX support" is reported: file structure, semantic content, layout
agreement and editing are separate gates ([QUALITY.md](QUALITY.md)).

Shared roadmap: [4.2](../../fltk-writer/roadmap.md). Engine contract:
[DOCX-PROFILE.md](../../../turjan-docengine/docs/DOCX-PROFILE.md). Decision:
[ADR 093](../../fltk-writer/docs/adr/093-docx-interchange-component.md). Table
specifics: [table plan, section F](TABLE-EDITING-PLAN.md#f-docx-table-interchange-status-2026-12-07).
Corpora research: [DOCX-COMPATIBILITY-CORPORA.md](DOCX-COMPATIBILITY-CORPORA.md).

## Principles

- **The canonical model leads.** OOXML is mapped onto Turjan++'s model, never the
  other way round. A feature enters the DOCX profile only after the model, layout,
  PDF output and editing of that feature exist; otherwise a file would import into a
  document the engine cannot lay out (`layout_document` rejects fields and anchored
  objects today).
- **Strict by default, explicit about loss.** An unsupported feature stops an
  import or export with a structured report. A host may continue with omissions only
  after the user has seen the report. Nothing is dropped silently.
- **Information versus unsupported.** A difference is *information* when the visible
  result is preserved and only a behavior or a link is lost (frozen autofit widths,
  theme colors normalized to their RGB fallback, character styles flattened into
  direct formatting). It is *unsupported* when content or visible formatting would be
  lost (lists, hyperlinks, headers, images, fields, comments, floating tables).
- **Bounded and offline.** 64 MiB packages, no DTD, no network, no macro execution,
  external relationships are never followed. Imports are fuzzed and run under
  AddressSanitizer.
- **Make or Reuse Open Source.** Reuse pinned MIT pugixml and miniz; document
  semantics stay ours. External corpora and validators are test equipment only.

## Delivered state

| Area | Import | Export | Notes |
| --- | --- | --- | --- |
| Package, limits, hostile input | yes | yes | OPC/ZIP/XML, mutation test, ASAN |
| Text, tabs, soft breaks, Unicode | yes | yes | UTF-8 canonical |
| Character formatting | yes | yes | font, size, weight, effects, color, highlight, spacing, scale, position, kerning |
| Character styles | flattened | n/a | informational; no character-style model yet |
| Paragraph formatting | yes | yes | alignment, indents, spacing, line spacing, tabs (left), keeps, page break, widow |
| Paragraph styles | yes | yes | base/next, resolved inheritance |
| Tables | yes | yes | nested, spans, borders, shading, rows, headers, margins; see table plan |
| Bookmarks | yes | yes | same-story ranges |
| Page setup | one section | one section | size and margins |
| Fields, hyperlinks, lists | reported | reported | not in the model or not laid out yet |
| Headers/footers, sections, columns | reported | n/a | no model |
| Images, text boxes, floating tables | reported | reported | no layout |
| Footnotes, comments, revisions | reported | reported | no complete model |

Open and Save As DOCX are available in Typelior since 2026-12-07 (below).

## Step 0 and 1: foundation and workflow (delivered)

- [x] D0 Bounded strict OPC/ZIP/XML import and export, structured reports, cancellation,
  deterministic output, Word 16.0.20625 open/save check, mutation and ASAN campaigns.
- [x] D1 **Open/Save As DOCX in Typelior.** File menu: *Open DOCX...* (Ctrl+O), *Save*
  (Ctrl+S, active once a path is known), *Save as DOCX...* (Ctrl+Shift+S). Native file
  chooser, last folder remembered, Dutch and English.
  - Opening replaces the working document as **one undoable edit**
    (`Edit::replace_document`, imported identities start at the ID frontier through
    `DocxOptions::first_id`). Undo restores the previous document and selection; a
    non-blank document asks for confirmation first. Recovery, the shared layout and all
    views keep working through the same document.
  - Unsupported content: a dialog lists the features by code, with counts and examples,
    and asks whether to continue without them. Declining changes nothing. The status
    line records the file name and how many features were left out.
  - Saving exports one immutable snapshot, writes a temporary sibling and renames it
    over the destination, so a failure never leaves a truncated file. The title shows
    the file name and an asterisk for changes since the last open or save.
  - Limits: import and export run on the GUI thread (bounded, but a very large file
    stalls the window); the DOCX path is not remembered across sessions because the
    working document is restored from the recovery store; no recent-files list,
    drag-and-drop, command-line open or document properties. Closing does not warn about
    changes not yet saved to the DOCX: the working document stays in the recovery store and
    the title asterisk shows them.

## Ordered steps

The order follows how often a feature occurs in ordinary Word documents and how much
model and layout work it needs first. Each step lists its gates; none is finished
until the engine, the host, an independent XML check, a Word open/save without repair
and the relevant fixtures agree.

### D2 Real-document usability (in progress)

- [x] Treat frozen autofit tables, theme-relative colors (ink, borders, shading) and
  character styles as information, because the visible result is kept. Autofit tables
  keep Word's last saved grid; later content-based resizing is not re-evaluated.
  Character styles are flattened along their `basedOn` chain.
- [ ] Readable report: map the ~60 report codes to localized one-line descriptions;
  show information notices after opening, not only omissions.
- [ ] Percent table widths: Word measures them against the text width plus cell-margin
  overhang (observed +2.4% in the first Word capture); align the engine and re-verify.
- [ ] Missing fonts: report a family that is not installed and the substitute.
- [ ] Settings that change layout (`w:settings` compatibility flags, default tab stop,
  even/odd) read or reported explicitly.
- [ ] Background import/export with progress and cancel (stop token, immutable
  snapshot), so large files never block the window.
- [ ] The 30-document smoke manifest from the corpora plan, with a per-feature
  pass/unsupported/information report instead of one score.

### D3 Inline fields

Blocked by layout: `layout_document` rejects documents with fields. Needs the
two-pass field evaluation the model already specifies (`evaluate_field`, page and
page-count context), inline field text in layout, caret/selection rules and update
policy. Then DOCX: `fldSimple` and complex `fldChar` fields for PAGE, NUMPAGES, REF
and PAGEREF; other field codes (TOC, DATE, MERGEFIELD) are preserved as cached text
and reported until their semantics exist.

- [ ] Layout and editing of fields; [ ] DOCX mapping; [ ] Word comparison of page
  numbers and cross references.

### D4 Hyperlinks

Model: semantic hyperlink ranges with an external target or a bookmark, plus tooltip
(open item in roadmap 4.2). Layout renders them as formatted text; the host activates
them and decides on any URL launch policy (the engine never fetches). DOCX:
`w:hyperlink` with `r:id` relationships and `w:anchor`; external targets stay strings.

- [ ] Model and history; [ ] layout/hit test; [ ] host activation and editing;
  [ ] DOCX mapping; [ ] recovery payload extension.

### D5 Lists and numbering

Model: numbering definitions (levels, formats, start, restart), a paragraph numbering
property and style-linked numbering; layout generates labels with hanging indents;
editing commands (toggle, promote/demote, restart/continue). DOCX: `numbering.xml`,
`numPr`, style-linked numbering, bullet fonts.

- [ ] Model; [ ] layout labels; [ ] editing UI; [ ] DOCX; [ ] Word comparison.

### D6 Sections, headers, footers and page numbering

Needs D3. Model: sections (page setup, break type, columns later), header/footer
stories per section (default, first, even/odd) and page-number restart. Layout draws
them per page with field values; DOCX: `sectPr`, `headerReference`/`footerReference`,
`titlePg`, `evenAndOddHeaders`.

- [ ] Model; [ ] layout; [ ] editing UI; [ ] DOCX; [ ] Word comparison.

### D7 Images and floating objects

Inline images need inline layout and input; anchored objects follow
[FLOATING-OBJECTS-PLAN.md](FLOATING-OBJECTS-PLAN.md) (physical placement, text
exclusion, floating tables). DOCX: DrawingML pictures (inline and anchored), media
parts and relationships (embedded only), alternative text, text boxes
(`mc:AlternateContent` with a DrawingML choice).

- [ ] Inline image layout; [ ] anchored layout; [ ] DOCX pictures; [ ] text boxes;
  [ ] floating tables through `tblpPr`.

### D8 Footnotes and endnotes

The model has footnote stories; layout, numbering and editing do not. DOCX:
`footnotes.xml`, `endnotes.xml`, separators and references.

### D9 The remaining style system

Named character styles and linked styles in the model, table styles with conditional
formatting (`tblStylePr`), latent styles. Afterwards flattening (D2) is replaced by
real style round trips.

### D10 Remaining paragraph and character features

Paragraph borders and shading, frames, drop caps, tab alignments and leaders, line
numbering, East Asian and complex-script properties (`bCs`, `szCs`, bidi), language
metadata. Each lands with model, layout, PDF and DOCX together.

### D11 Review: comments and tracked changes

Needs the review model of roadmap 6.2 (author, time, accept/reject, history
attribution). DOCX: `w:ins`, `w:del`, `rPrChange`/`pPrChange`, `comments.xml` with
replies. Not a visual-only feature: history semantics must be designed first.

### D12 Preserving what is not understood

Policy and mechanism for opaque parts (custom XML, charts, SmartArt, embedded
objects, VBA is refused): keep the relationship graph and re-emit untouched parts, or
declare a lossy save. This decides whether "open, edit, save" can avoid destroying
content the engine cannot represent. Until then the omission dialog is the contract.

### D13 Qualification at scale

Stratified corpus beyond 30 documents, optional Open XML SDK validation, Word
open/save without repair for every export, Word-rendered PDF comparisons measured
separately from structure, long-document and memory bounds, continued mutation and
sanitizer runs, non-Windows platforms. A compatibility report lists per-feature
status; it never reduces to one number.

### D14 Host polish

Recent files, drag-and-drop and command-line open, save-a-copy, document properties
(`core.xml`), refusal messages for password-protected or macro files, a read-only
compatibility banner, remembering the DOCX path across sessions, and DOCX-specific
autosave behavior next to the SQLite recovery store.

## Verification

Engine: `turjan-document-contracts` (replacement, atomicity, ID frontier).
Typelior: `tests/docx` (roundtrip including open into a live document, independent
ZIP/XML checks, hostile packages, normalizations, damaged-XML mutations, pinned
fixtures, optional Word capture), `typelior-docx-workflow-model` (open/undo, recovery
codec, omissions, atomic save, failures), and the native application smoke
(real files, shared views and layout, undo/redo of Open). Windows is the qualified
platform; other platforms, network paths, fsync durability and very large files are
not.

## Risks and open decisions

- Freezing autofit and flattening character styles trade future editing behavior for
  openable files; the information notice must stay visible until D9 and a real autofit
  model exist.
- Importing a field, list or object before its layout exists would produce a document
  the engine cannot display; keep the report-and-refuse behavior until each model and
  layout step lands.
- Word-specific behavior (compatibility mode, rounding) is only known where an owned
  Word capture exists; extend captures per step instead of assuming.
- Saving a document that contains features the exporter drops is possible only with an
  explicit omission approval; a lossless "preserve" mode (D12) is a separate design.
