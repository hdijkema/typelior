# Style management and document properties

The owner's Word dialog references establish behavior to evaluate, not a requirement
to reproduce every dialog/feature at once. Controls must affect canonical document
state, layout/export and recovery before they are presented as functional.

| Reference option | Engine responsibility | Current delivery / later work |
| --- | --- | --- |
| Name/type | Stable definition identity, unique UTF-8 name; paragraph versus character styles | Managed paragraph definitions, rename and stable keys; named character/list styles later |
| Based on | Optional properties and validated acyclic base graph | Per-property definition inheritance, maximum base depth 64; updates propagate to descendants/usages |
| Next paragraph | Stable next-style reference and Enter behavior | Implemented; zero retains current style; soft breaks and table splitting do not invoke next-style |
| Font family/size/B/I | Resolved character inputs and exact face shaping | All discovered Windows families plus bundles; lazy real-face loading, variable-instance resources and inherited/explicit size/B/I |
| Underline, strikeout, color, highlight, superscript/subscript | Authored properties and common RGB/PDF/ink bounds | Initial profiles implemented; advanced underline/font-specific policies remain open |
| Capitals, hidden, shadow/outline/relief and advanced fonts | Display/shaping/paint/visibility policy | Later engine/UI slices; no inert controls |
| Alignment, spacing before/after, side/first-line indents | Inherited paragraph geometry | Definition properties and dialog; existing canonical geometry applies |
| Line spacing, keep next, keep lines, widows/orphans, outline levels | Line metrics, paragraph groups, page-break decisions | Later engine work with screen/PDF pagination fixtures |
| Page break before | Definition property plus explicit paragraph override | Implemented; changing a style does not erase explicit paragraph boundaries |
| Tabs | Authored stops, alignment and leader shaping | Inherited positive increasing left stops; list/Set/Delete/Clear all in points; aligned/decimal/bar tabs and leaders later |
| Borders/shading and distance to text | Paragraph/page borders, fill, geometry and paint precedence | Later; distinguish document appearance from UI theme CSS |
| Language and proofing | Text/style language, shaping and proofing inputs | Per-range language/proofing flags and provider integration later; not a GUI-only selector |
| Frames/wrap | Anchored object/frame properties, flow and object interaction | Own object layout/editing package; not ordinary paragraph-style metadata |
| Bullets/numbering | List definitions, levels, counters and restart/continuation | Separate semantic list model linked to paragraph styles; not typed bullet/number prefixes |
| Add to gallery | Host presentation of actual document definitions | Six default-key styles remain in ribbon; custom styles apply through manager; dynamic custom gallery membership later |
| Automatically update | Explicit command/policy for deriving a definition from direct edits | Later; ordinary typing never silently rewrites every use |
| Document/template scope | Owned definitions and import/export/template policy | Document/recovery scope now; reusable templates and set-as-default later |
| Keyboard shortcuts | Stable host style commands and conflict handling | Later host bindings; no native key codes in the engine |
| Preview | Same resolved property model and canonical font/layout | Canonical contextual main sample and Font-child sample; gallery thumbnails remain native illustrative UI |

## Current inheritance boundary

Definitions inherit each absent font/layout property from a base (or defaults).
Linked paragraphs cache resolved values for immutable layout snapshots. Paragraph
manual overrides remain group-scoped (font versus layout), matching existing
StyleOrigin. Direct text spans still contain full resolved font values; they are
preserved on definition updates and can mask changed base font properties. A finer
per-property direct-format layer, named character styles and paragraph-mark
semantics are required before claiming Word's complete style precedence behavior.
Applying a style explicitly clears direct character spans; updating it preserves them.

Removal preserves resolved paragraph appearance and detaches links. Definitions
used by other definitions as base/next must be reassigned before removal. Invalid
names/keys, missing references, duplicate identities and base cycles reject an
entire command. Ordinary edits/history, multi-window snapshots and host recovery
remain the only publication paths. See
[ADR-043](../../fltk-writer/docs/adr/043-managed-paragraph-styles.md).

## Focused dialog composition (2026-12-01)

Format at the bottom-left now opens implemented Font, Paragraph and Tabs children.
Metadata and resolved summaries stay in the compact main manager. Boolean style
values use an active three-state checkbox: check=on, empty=off, gray dash=inherit.
The tooltip/legend explains this without relying only on gray color. Tabs now uses
explicit list/Set/Delete/Clear all actions with an inheritance checkbox. Child OK
is private until main OK/save-or-apply, and both cancellation levels preserve authored
state. Border/language/frame/list/shortcut entries remain disabled pending the
engine/property packages in the table above. No property or persistence changes.

## Direct controls and font effects (2026-12-01)

Modify style now exposes family/size/B/I, alignment, spacing and indentation over
the same private draft as the nested dialogs. Its sample uses canonical layout
with dim neighboring paragraphs; Font also uses actual engine resources. Main OK
and an apply checkbox replace the two separate save buttons. All available Windows
family names are shared with Home; see [fonts](FONTS.md) for loading/format limits.

The requested effects are separate canonical features, not merely checkbox labels.
Basic decoration/color/script profiles are implemented; the table distinguishes
them from remaining effects:

| Effect | Engine/output responsibility | Current delivery / remaining semantics |
| --- | --- | --- |
| Strikeout / double strikeout | Authored decoration, exact font-derived position/thickness, RGB/PDF ink and bounds | Implemented inherited/none/single/double; single and double are mutually exclusive |
| Superscript / subscript | Authored baseline/scale policy, metrics, hit/caret/selection and line geometry, output | Initial normal/super/sub profile implemented; original Unicode retained; font-specific policies remain open |
| Small caps | OpenType smcp/c2sc policy, explicit unsupported-feature behavior, matching glyph/Unicode export | Optional property; preserve original text, avoid silent lowercase rewriting |
| All caps | Display transformation with authored-to-display cluster mapping, locale, selection and PDF extraction policy | Optional property; original UTF-8 remains canonical |
| Hidden text | View/print/export visibility policy, pagination, editing/search and recovery | Authored optional flag; show-hidden is host view policy |
| Shadow / outline | Glyph paint style, ink extents, clipping/repaint, vector/PDF behavior | Optional effects; avoid confusing UI theme with document appearance |
| Emboss / engrave | Defined opposing relief paint, palette, bounds and PDF semantics | Distinct appearance policy with inherited/default state |
| Underline / text color / highlight | Authored decoration/colors, inheritance, RGB/PDF and selection interaction | Implemented automatic/inherited versus explicit RGB/none; advanced underline modes/color remain open |

Additional effects need undo/snapshots, property-level inheritance and an explicit backward
reader/writer strategy before a functional UI checkbox is exposed. Super/sub and
single/double strikeout need constrained groups, even if the UI uses checkboxes.
Property effects also need cell/paragraph preview, actual screen/PDF checks and
repaint coverage; a control appearing checked is not proof of implementation.
Next work includes independent paint-run typography, advanced underline variants,
font-specific scripts, caps/visibility and richer paint. The implemented initial
profile does not complete the Word effects panel.

## Missing installed variants

The existing family/B/I properties now permit synthesized missing effects over the
closest real face. Actual matching designs still take priority. This changes no
style inheritance or stored fields; main/child previews and PDF consume the same
engine face effects. Other effects above remain unimplemented. See [fonts](FONTS.md).

## Initial character appearance delivered (2026-12-01)

The implemented initial profiles are:
none/single/double underline/strike; explicit RGB/automatic text color; RGB/no-
highlight; normal/super/sub. They now participate in patches, mixed selection,
inheritance, typing, undo, RGB/PDF and bounded v5 recovery. Font child dialogs expose
them for definitions and direct selection; Home exposes common actions. Explicit
hex/auto/empty distinguishes color from inheritance/keep. Clear returns direct spans
to paragraph bases. Selected-text upper/lower/toggle uses Unicode simple mapping
and preserves styled pieces after byte-width changes.

Still open: dotted/dashed/wavy/word-only underline and its own color, font-specific
script policies, contextual/multi-scalar/locale-sensitive casing, caps-as-display,
hidden/shadow/outline/relief, advanced OpenType controls and
Word-equivalent precedence/typography. Case menu is disabled at an empty selection.
Script policy is 65% size and -35%/+20% baseline. Paint boundaries currently split
shaping, so cross-color kerning/ligatures need qualification. Font dialog colors
retain #RRGGBB/auto/empty and add reusable visual palettes plus byte-RGB/hex editing.
This is a functional initial profile, not full Word parity.

## Book typography priority

Character tracking is a concrete book-composition requirement. The next typography
package must author expanded/condensed spacing in points, carry inheritance/mixed/
typing/undo state, and update cluster advances/carets, line breaks, pagination,
tables, screen/PDF and recovery together. Horizontal scale, custom raise/lower and
kerning thresholds are separate authored properties, not substitutes for tracking.
OpenType ligature/figure/stylistic controls must reflect real font capabilities.

These properties are not yet implemented. Existing HarfBuzz shaping does not by
itself provide Word's configurable tracking/scale/kerning-threshold controls. The
new grouped Font dialog therefore presents only effective existing properties.
Color palettes now come from the separate native component; no new canonical
properties or payload version accompany that UI refinement.
