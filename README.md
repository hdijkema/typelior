# Typelior

Start with the [current architecture](docs/ARCHITECTURE.md),
[roadmap](docs/ROADMAP.md#shared-progress-at-a-glance) and [qualification](docs/QUALITY.md).

Typelior is a native word processor built on fltk-writer. Your typing companion for life.
The current version is an early working application, with Word parity or better as
its long-term qualification target.

It now starts with one central editable page view, a native menu/ribbon and a
status bar. Type directly; use Enter for a paragraph, Shift+Enter for a line break
and Ctrl+wheel to zoom. Undo/redo, plain cut/copy/paste, selected-character
family/size/B/I, underline/strike, colors/highlight and super/subscript use the
same document authority. Clear, selected-text case conversion and paragraph alignment
also use canonical commands. View/New window opens
another native view of the same document and history. Office light/dark chrome
uses the reusable fltk-css and fltk-toolbar components. Visual color palettes and
Standard/Custom RGB editing use the independent fltk-colorchooser component.

Use the Home **pilcrow** button, **View / Formatting marks** (Dutch:
**Beeld / Opmaakmarkeringen**) or **Ctrl+Shift+8** to inspect paragraph ends,
manual line breaks, spaces/NBSP, tabs and cell ends. This screen-only preference
is remembered and shared with new windows; it does not change layout or export.

Paragraph formatting now includes **No space between paragraphs of the same style**
(Dutch: **Geen afstand tussen alinea's met dezelfde stijl**). Direct/style edits,
DOCX, recovery, pagination and table row measurement share this property. Its gray
state retains existing values or inherits from the base style.

Normal startup restores one local working document automatically from
`%LOCALAPPDATA%/Typelior/recovery/document.sqlite`, or starts empty. Recovery is
unencrypted SQLite with recent full checkpoints. Closing flushes the current
revision. See [recovery behavior and limits](docs/RECOVERY.md).

Step 4.1 remains in progress: basic editing/recovery is implemented, while real
Windows IME candidate UI, external clipboard and navigation refinements remain
unqualified/open. DOCX files open and save through the File menu (strict, with an
omission report; see [the DOCX plan](docs/ROADMAP.md#docx-docx-support-plan)); rich-object editing,
Scheme and AI providers are not implemented yet. Windows installed-family discovery, lazy exact-face loading and a searchable
font chooser are implemented. The bundled fonts stabilize the reference profile;
portable document-font packaging and full Word typography remain later work.

- [Build, run and architecture](docs/DEVELOPMENT.md)
- [Shared roadmap and checkboxes](docs/ROADMAP.md#shared-progress-at-a-glance)
- [Editing contract](../fltk-writer/docs/EDITING.md)
- [Module map and per-source designs](docs/MODULES.md)
- [Phase 3 qualification](docs/ROADMAP.md#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered)
- [Word comparison targets](docs/QUALITY.md)
- [Optional reference corpus](tests/reference/README.md)

Application workflows/integration/reference tests live here. The standalone
[Turjan++ engine](../../turjan-docengine/README.md) owns canonical state/commands/
layout; fltk-writer owns native widgets. Typelior's headless consumers link turjan
packages directly, and native code uses the widget package. Source and installed
modes remain supported. No Word process or network is required for normal builds.

New maintained sources grant LGPL-3.0-or-later. The original root GPLv2 LICENSE is
retained; [license inventory](LICENSES/README.md) describes source/dependency scope.
Preview fonts remain separately under SIL-OFL-1.1. Other platforms, clean-machine
packaging, performance targets and Word equivalence remain release qualifications.

Home now includes three bundled font families (Liberation Serif/Sans/Mono), editable
point sizes, six paragraph-style presets, alignment/indent controls and paragraph
spacing settings. Family/size/B/I format selected letters/words or future typing;
alignment/indents/styles apply to touched paragraphs. Managed paragraph definitions
now support optional-property inheritance; named character styles remain later work. See the
[Home implementation/limits](docs/DEVELOPMENT.md#functional-home-paragraph-formatting-2026-11-30).

The Home ribbon now uses reusable native columns, split-menu actions, a gallery,
SVG command icons and compact groups at narrower widths. Compact groups expose
the same controls in a Close/Escape panel. See the
[component API](../fltk-ribbon/API.md) and
[implementation progress](docs/ROADMAP.md#stage4-phase-41-progress---initial-editor-and-typelior-application). Font enumeration, underline/
color/highlight and table-column resizing remain future work.

Font family, size, bold and italic now format selected words/letters; at a caret
they set future typing style. Paragraph alignment/indents and presets remain
separate. Engine SDK 0.3 and all static consumers must match. Existing recovery
files remain readable; direct spans use payload v3 and named definitions v4 inside SQLite.
See [progress](docs/ROADMAP.md#stage4-phase-41-progress---initial-editor-and-typelior-application) and
[architecture decision](../fltk-writer/docs/adr/042-selected-character-formatting.md).

Use **Format / Styles...** or the Styles caption launcher to create, rename,
modify, delete or apply a paragraph style. Base/next style, inherited font/paragraph
properties and an illustrative preview are available. Cancel changes nothing;
updates reach linked usages and undo restores the entire operation. Existing
copied presets become linked only when explicitly applied. See the
[style capability map](docs/STYLE-CAPABILITIES.md) for the supplied Word options,
engine responsibilities and remaining scope.

The style manager's bottom-left **Format** menu now opens **Font**, **Paragraph**
and **Tabs** editors. Checkbox states mean checked=on, empty=off, gray dash=inherit.
Child changes remain private until the main style is saved. The remaining property
windows are planned; unsupported menu entries are disabled.

The Windows paginated UI now offers installed font families in Home and style
editors, with lazy exact-face acquisition and canonical style samples. See
[font behavior/limits](docs/FONTS.md) and [current progress](docs/ROADMAP.md#stage4-phase-41-progress---initial-editor-and-typelior-application).

The Styles group's corner launcher opens a dockable/floating style list. Right-click
a ribbon style or use a list-row arrow for Apply, Update, Modify, Rename, usage
navigation and gallery membership. Show preview displays exact style-name samples.
Three-state style effects retain explicit inheritance. Panel/gallery preferences
are currently session-only. See [workflow](docs/DEVELOPMENT.md#styles-pane-and-shared-actions-2026-12-02).

The style list now uses native table hit testing and reusable fltk-cell drawing.
Escape leaves editing windows open while retaining native dialog/menu cancellation.
The main window remembers position/size/maximization per logical display profile
through fltk-utils; document storage is unchanged.

## Book character typography (2026-12-02)

The Font dialog now includes functional Advanced controls for horizontal scale, tracking, manual baseline and kerning policy/threshold. Shared native style/selection drafts resolve through Turjan 0.6 and the canonical preview; command routing, mixed state, typing and conditional v7 SQLite checkpoint payloads retain the same properties. See [contract, architecture, qualification and limits](../../turjan-docengine/docs/BOOK-TYPOGRAPHY.md). Paragraph direct/style dialog convergence and canonical line spacing/text-flow are the next package.

## Shared Paragraph dialog, first slice (2026-12-02)

Direct formatting and style definitions now use one private native composition
for alignment, side/first-line/hanging indents, before/after spacing, page-break
and live canonical preview. Tabs opens the existing editor; nested OK remains
private until Paragraph OK. Empty/gray means keep or inherit according to context.
Mixed state, explicit false/empty, atomic Undo and unsupported cell-break rollback
are qualified. No new engine or checkpoint/SQLite format is introduced here.
Canonical configurable line spacing and remaining text-flow rules are next;
this first slice does not claim their behavior or complete Word-dialog parity.
See [decision and next steps](../fltk-writer/docs/adr/059-shared-paragraph-dialog.md).

## Current paragraph and architecture increment

See [current responsibilities and contracts](docs/ARCHITECTURE.md) for SDK 0.7 line spacing, private host dialog composition, optional native numeric controls, recovery compatibility and explicit remaining architecture/performance work.

The formatting UI now has a [detailed sub-plan](docs/ROADMAP.md#formatting-formatting-dialogs-delivery-plan). Ordinary
startup defaults to Dutch; choose Beeld/Taal to switch to English. The language is
remembered independently of the document. See [translation scope](docs/TRANSLATION.md).

## Current table interaction increment

Tracked cell/row/column/table selections, plain TSV copying, selected-content clearing
and selected-band operations now share canonical history. First properties cover
physical widths/distribution, in-flow alignment/indent and title/description.
The engine is SDK 0.11; fltk-writer is 0.1.4. Rebuild static consumers.
See [contracts, progress and remaining scope](docs/ROADMAP.md#tables-table-editing-plan). Merge/split and spanning coverage are delivered in B.1. Table split/join, Row/Cell
properties, headers, borders/shading, floating wrap and captions remain open.


Table work uses SDK 0.14 and writer 0.1.8: row/corner resizing, auto fitting,
percent widths, cell margins, shared styled borders, fills/patterns and presets.
See [the table plan](docs/ROADMAP.md#tables-table-editing-plan) for delivered items and explicit
remaining text-orientation, professional-flow and qualification gates. The model,
widget and native private-draft controls share one canonical geometry/history path.


SDK 0.15 / writer 0.1.9 additionally provides horizontal/90/270 cell text through
Cell properties, with projected selection/caret/input, correct physical auto-fit,
searchable PDF and conditional v17 recovery. The table plan keeps remaining
professional-flow and full physical/DPI/Word qualification gates explicit.
