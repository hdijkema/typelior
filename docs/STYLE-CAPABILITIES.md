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
| Underline, strikeout, color, highlight, superscript/subscript | Authored properties and common RGB/PDF/ink bounds | 18 underline profiles and own color, restricted strike/scripts implemented; font-specific metrics remain open |
| Capitals, hidden, shadow/outline/relief and advanced fonts | Display/shaping/paint/visibility policy | Canonical initial effect profiles and Font checkboxes implemented; advanced OpenType/visibility remains open |
| Alignment, spacing before/after, side/first-line indents | Inherited paragraph geometry | Definition properties and dialog; existing canonical geometry applies |
| Line spacing, keep next, keep lines, widows/orphans, outline levels | Line metrics, paragraph groups, page-break decisions | Implemented metrics/keeps/widow and outline metadata with fixtures; outline navigation remains open |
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

The Font tab now uses three visible family/face/point lists, text/underline color,
graphic underline selection, a three-column effect grid and canonical preview.
Highlight is a ribbon marker, not a control in this dialog. Gray means inherit/keep;
Reset clears the private font draft. Cancel never publishes.

| Effect | Delivered profile | Remaining qualification |
| --- | --- | --- |
| Strike / double strike | One optional none/single/double value, mutually exclusive checkboxes | Word/font metric parity |
| Super / subscript | One normal/super/sub value, 65% size and -35%/+20% baseline | Native font script metrics |
| Small caps | Original text retained; lowercase display uppercase at 80%, capitals full size | Font-designed OpenType smcp/c2sc |
| All caps | Unicode simple display mapping at original byte clusters | Locale/context/multi-scalar casing |
| Hidden | Zero-width logical endpoints; no painted runs/default PDF content | Show-hidden view/print policy; paragraph/break structure remains active |
| Shadow / outline | Offset glyph path / background fill plus contour, expanded bounds | Word/compositing equivalence |
| Emboss / engrave | Opposing relief paths; mutually exclusive flags | Font/Word-specific appearance |
| Underline | 18 profiles, Unicode words-only, own RGB/automatic ink | Underlining tabs/collapsed trailing spaces |

All properties participate in inherited definitions, mixed selection, typing,
undo/snapshots and conditional v6 recovery. PDF and bitmap consume the same layout.
ActualText-aware Poppler verifies original caps text; pypdf ignores that PDF mapping.

## Missing installed variants

The existing family/B/I properties now permit synthesized missing effects over the
closest real face. Actual matching designs still take priority. This changes no
style inheritance or stored fields; main/child previews and PDF consume the same
engine face effects. The initial effect profiles below are now implemented. See [fonts](FONTS.md).

## Initial character appearance delivered (2026-12-01)

The implemented initial profiles are:
none/single/double underline/strike; explicit RGB/automatic text color; RGB/no-
highlight; normal/super/sub. They now participate in patches, mixed selection,
inheritance, typing, undo, RGB/PDF and bounded v5 recovery. Font child dialogs expose
them for definitions and direct selection; Home exposes common actions. Explicit
hex/auto/empty distinguishes color from inheritance/keep. Clear returns direct spans
to paragraph bases. Selected-text upper/lower/toggle uses Unicode simple mapping
and preserves styled pieces after byte-width changes.

The earlier initial profile is extended by SDK 0.5: patterned/own-color underline,
display capitals, synthetic small capitals, default hidden omission and glyph paint
effects now have functional native controls and v6 recovery. Still open are font-
specific scripts, OpenType small caps/features, locale/context casing, show-hidden
policy, independent paint-run kerning/ligatures and Word-equivalent typography.
The Font dialog preserves existing marker properties while editing font effects.

## Book character typography (2026-12-02)

Advanced now exposes editable scale, expanded/condensed spacing, raise/lower and
font-default/off/from-size kerning with exact preview. Selection uses keep-existing;
definitions use inheritance. Reset/child Cancel/parent Cancel preserve draft ownership.
All five canonical properties participate in mixed selection, pending typing,
inheritance/history and conditional v7 recovery. Marker controls remain on Home.
See [units, bounds, geometry and explicit limits](../../../turjan-docengine/docs/BOOK-TYPOGRAPHY.md).
New Word typography reference capture, OpenType authoring and cross-paint kerning
remain open. Paragraph line spacing/text-flow follows this increment.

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

## Two-page Paragraph and line spacing

The shared direct/style editor now has native Indents and spacing / Text flow tabs,
centimeter side/special indents, point spacing, native optional spinners and a
canonical illustrative preview. Single/1.5/double/multiple/minimum/exact values
are functional throughout inheritance, mixed selection, history, cells, pagination,
PDF and conditional v8 recovery. Text flow currently exposes page-break-before;
keep/widow controls await their actual engine rules. No Word parity is claimed.
See [architecture and open work](ARCHITECTURE.md).


## Contextual spacing (2026-12-09)

The shared Paragraph spacing tab supports same-style spacing through one canonical
optional style property, direct/mixed edits, atomic Undo and recovery v23. The
engine derives body/cell/rotated/fragment gaps without rewriting before/after
amounts; strict DOCX preserves true/false/inheritance. The legacy reverse-in-tables
switch, general noncontextual Word spacing and auto-spacing remain outside this
slice. See the single ROADMAP formatting 2.2 entry and ADR 099.
