# Style management and document properties

The owner's Word dialog references establish behavior to evaluate, not a requirement
to reproduce every dialog/feature at once. Controls must affect canonical document
state, layout/export and recovery before they are presented as functional.

| Reference option | Engine responsibility | Current delivery / later work |
| --- | --- | --- |
| Name/type | Stable definition identity, unique UTF-8 name; paragraph versus character styles | Managed paragraph definitions, rename and stable keys; named character/list styles later |
| Based on | Optional properties and validated acyclic base graph | Per-property definition inheritance, maximum base depth 64; updates propagate to descendants/usages |
| Next paragraph | Stable next-style reference and Enter behavior | Implemented; zero retains current style; soft breaks and table splitting do not invoke next-style |
| Font family/size/B/I | Resolved character inputs and exact face shaping | Three bundled families in UI, inherited or explicit size/B/I; system-font enumeration later |
| Underline, strikeout, color, highlight, superscript, capitals, advanced fonts | Authored character properties and shaping/paint/PDF semantics | Later engine and UI slices; no inert controls |
| Alignment, spacing before/after, side/first-line indents | Inherited paragraph geometry | Definition properties and dialog; existing canonical geometry applies |
| Line spacing, keep next, keep lines, widows/orphans, outline levels | Line metrics, paragraph groups, page-break decisions | Later engine work with screen/PDF pagination fixtures |
| Page break before | Definition property plus explicit paragraph override | Implemented; changing a style does not erase explicit paragraph boundaries |
| Tabs | Authored stops, alignment and leader shaping | Inherited positive increasing left stops; UI uses points separated by semicolons; aligned/decimal/bar tabs and leaders later |
| Borders/shading and distance to text | Paragraph/page borders, fill, geometry and paint precedence | Later; distinguish document appearance from UI theme CSS |
| Language and proofing | Text/style language, shaping and proofing inputs | Per-range language/proofing flags and provider integration later; not a GUI-only selector |
| Frames/wrap | Anchored object/frame properties, flow and object interaction | Own object layout/editing package; not ordinary paragraph-style metadata |
| Bullets/numbering | List definitions, levels, counters and restart/continuation | Separate semantic list model linked to paragraph styles; not typed bullet/number prefixes |
| Add to gallery | Host presentation of actual document definitions | Six default-key styles remain in ribbon; custom styles apply through manager; dynamic custom gallery membership later |
| Automatically update | Explicit command/policy for deriving a definition from direct edits | Later; ordinary typing never silently rewrites every use |
| Document/template scope | Owned definitions and import/export/template policy | Document/recovery scope now; reusable templates and set-as-default later |
| Keyboard shortcuts | Stable host style commands and conflict handling | Later host bindings; no native key codes in the engine |
| Preview | Same resolved property model; exact document preview should use canonical layout | Native illustrative draft font preview now; complete paragraph/page preview later |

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
is private until main Save/Apply, and both cancellation levels preserve authored
state. Border/language/frame/list/shortcut entries remain disabled pending the
engine/property packages in the table above. No property or persistence changes.
