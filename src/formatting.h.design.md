# Headless application paragraph-formatting policy

This application module resolves touched paragraphs, common/mixed values and
formatting commands without a widget, font resolver, file or second document model.
It uses public turjan::core types. GUI controls and tests call the same functions.

paragraph_targets uses owning story blocks, supports reversed ranges and excludes
a final paragraph when its endpoint is at offset zero. A caret targets one paragraph.
Endpoints must be scalar-aligned UTF-8 within one body/cell/footnote/endnote story. A property edit
does not split text, so it need not reject a scalar endpoint inside a grapheme
formed by external text changes. Intervening tables and cross-story ranges reject.

ParagraphFormat holds one optional common value per property plus target count.
An empty value means mixed, never an inferred/default value. ParagraphFormatPatch
changes only its present properties; empty preserves existing values. apply_format
issues one atomic Document edit, retaining text, identities, references and live
selections. Only the overridden character/layout group becomes direct formatting.
An empty patch or already equal complete styles creates no revision.

apply_preset resolves one of six application presets: Normal, Heading 1/2, Title,
Subtitle and Quote. It replaces resolved paragraph formatting while preserving an
explicit page-break-before. Names/origins persist in existing fields. These are
copied presets, not a linked stylesheet, inheritance/definition editor or automatic
next-paragraph style. change_indent keeps relative differences and clamps left
indent to 0..14400 twips; an unchanged clamp is a no-op.

parse_points accepts dot/comma decimals and surrounding ASCII whitespace, rounds
to authored twips and rejects malformed/nonfinite/overflow input. Empty means keep
existing/mixed. point_text returns normalized decimal points or empty for mixed.
The GUI separately limits font sizes to 1..200 pt; model style validation remains
the authority for semantic property values. Actual layout still enforces page/cell
width and overflow limits. Character-run selection is owned by TextEditor; the GUI routes character commands there.

Ownership: snapshots are retained owning values; returned IDs/summary values are
owned. Document commands require its owner thread and publish through Edit::set_style.
There is no GUI/thread worker/IO. Headless tests cover mixed values, Unicode/range
boundaries, patches, presets/provenance, exact atomic undo, references, cells, empty
and invalid operations, point parsing, indent clamps and checkpoint import.

The paginated host now uses these functions only for paragraph/default/preset
policy. Actual selected-character patches and typing state belong to TextEditor;
the diagnostic nonediting view retains whole-paragraph controls. Preset application
also clears direct character spans so its new defaults take effect everywhere in
each touched paragraph, with the original page-break preservation contract.

## Managed styles, SDK 0.3

The preset_style helper remains default resolved UI data; preset_definition produces an optional-property NamedStyle specification and ensure_preset registers/reuses it within an Edit. Actual apply_preset is linked, not copied. ParagraphFormat adds optional style_id; mixed IDs are absent.

font_families borrows the application catalog in paginated builds (bundled plus
installed Windows names); headless/diagnostic consumers retain three bundled
families. It discovers metadata only: exact-face acquisition stays in FontCatalog.
All UI family choices share these names; no authored format changes are needed.

## Compact Font group and appearance

Projection/patch structs append independent underline/strike/color/highlight/script
optionals. Missing selection values mean mixed; command absence means keep.
Paragraph alignment/geometry semantics and the four font fields remain unchanged.

## Font tab and effect delivery (2026-12-01)

Host paragraph/character projections and patches include all SDK 0.5 effect properties
without a second document model. Optional absence retains mixed/keep semantics.

## Style-pane and raster qualification (2026-12-02)

body_paragraphs accepts a nonnull immutable snapshot and returns body/nested-cell paragraph IDs in authored block order, without mutation. It is used for style usage counts/navigation; invalid/null snapshots throw.

## Book character typography (2026-12-02)

ParagraphFormat/Patch append the five optional book character properties for host command routing. Empty means mixed/unchanged, never an implicit reset. Engine values and validation remain authoritative.

## Shared Paragraph dialog (2026-12-02)

ParagraphFormat and ParagraphFormatPatch now carry optional page_break_before and tabs, using the existing canonical types. Present false and an empty vector remain authored values; absence means mixed/unchanged. This is host-only structure growth and requires no engine/checkpoint format change.

## Paragraph/architecture increment (2026-12-02)

Host carriers append optional atomic LineSpacing for independent mixed queries and patch routing; absence means mixed/keep, not explicit single.

## Paragraph pagination (2026-12-03)

ParagraphFormat and its patch include optional keep_with_next/keep_lines/widow_control. Query absence means mixed; patch absence means preserve every target. Explicit false remains an authored change.

## Structural tables (2026-12-04)

Named paragraph_format_for/apply_format_to/apply_preset_to/change_indent_to APIs accept explicit ParagraphId vectors for structural cell selections. Existing TextRange APIs retain their half-open single-story policy. Callers must supply IDs from the current snapshot; canonical transaction validation remains the failure boundary.

## Relative indentation contract (2026-12-08)

The toolbar interval is 0..14400 twips extended to include the current value; this preserves imported outdents and avoids an outward button moving text inward. Inward steps retain their actual delta. Signed values are supported by explicit ParagraphFormatPatch edits and the paragraph dialog.

## Contextual patch/query (2026-12-09)

ParagraphFormat and ParagraphFormatPatch include optional contextual_spacing. Query absence means mixed; patch absence means no change. Explicit false is an edit. Existing canonical targets, group provenance and atomic history apply.


## Explicit ligature policy (2026-12-09)

ParagraphFormat query/patch append optional LigatureMode, preserving mixed/keep semantics and explicit none. The paged host still delegates character changes to canonical TextEditor; diagnostic paragraph formatting uses the same property.
