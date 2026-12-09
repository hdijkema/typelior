# Paragraph and tab-stop dialog execution

This module owns native Paragraph/Tabs composition, not document commands or font
discovery policy. edit_paragraph_properties keeps a local NamedStyle copy and
composes Indents and spacing / Text flow tabs plus one illustrative preview.
Alignment, centimeter side/special indents, point before/after, line-spacing
rule/value and tri-state page break feed one read callback. measure converts
presentation numbers to checked integer twips once; OptionalNumber preserves
unedited numeric precision. Special plus positive magnitude maps to signed first
line/hanging indent. Line spacing maps presets to canonical multiples or physical
minimum/exact values, changing the amount's units/bounds deliberately.
Preset changes synchronize the effective line amount, so Double followed by
Multiple starts from 2.0 rather than an older disabled input value.

update resolves the private draft and renders a synthetic sample through Turjan;
invalid intermediate edits show an error in the sample without publishing state.
The preview illustrates style behavior, not the actual target paragraph/cell width.
Nested Tabs OK changes only current.layout.tabs. Parent Cancel discards it; final
OK validates and returns only layout. Callback function objects and preview resources
remain alive through the modal loop; FLTK parents own child widgets.

edit_tab_properties retains the native list/Set/Delete/Clear editor. Absence and an
explicit empty list differ; inherited stops or direct keep-existing values retain
their context-specific meaning. Advanced tab alignment/leaders and additional
text-flow/outline/mirroring controls are not implemented here.

Native app probes exercise all six line-spacing choices, cm/comma input, nested
Tabs, child/parent cancellation, accepted patches and Undo, with light/dark captures.
Headless/layout/PDF fixtures qualify the canonical rules separately. See
[architecture](../docs/ARCHITECTURE.md) and [engine contract](../../../turjan-docengine/docs/PARAGRAPH-FORMATTING.md).

## Compact property layout

The native two-page window is now 560 by 555 logical pixels, with 24px numeric/menu
fields and closer row spacing. Both palettes use scoped 13px dialog text. Before
replacing the changing line-amount caption, its parent is invalidated so the previous
caption is erased in full. All captions/options/tooltips go through Presentation.
The Text flow page still exposes only implemented page-break-before behavior.

## Paragraph pagination (2026-12-03)

Text flow now composes existing native tri-state controls for widow/orphan, keep-with-next and keep-lines, followed by page-break-before. Local draft read/preview/OK includes them; selection mixed and definition inheritance remain distinct from explicit false. No inert controls are added.

## Signed side indents (2026-12-08)

Left/right fields accept signed centimeter values and round once into signed Twips at the model boundary. The range is set before loading the value, preserving imported negative outdents. Other spacing and first-line magnitude fields remain nonnegative. Blank values retain inheritance/mixed semantics; a local draft and existing Cancel/OK transactions remain unchanged. The application smoke test enters negative values through the actual dialog.

## Same-style spacing option (2026-12-09)

The spacing tab adds a reusable tri-state checkbox at y=300. On/off/gray mean explicit true/false versus inherit or keep existing. read/update include it in the local draft and live preview. OK applies only validated local state; Cancel and nested dialogs retain their existing private behavior.
