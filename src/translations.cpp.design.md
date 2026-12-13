# Current Dutch UI messages

An immutable table maps stable English GUI message IDs to Dutch UTF-8 values.
Universal character escapes preserve accented characters independently of Windows
source codepages. A direct scan returns the first matching value or unchanged ID.
This small chrome catalog needs no runtime path, generated code or additional SDK.
No document content, font family, style key or command history is rewritten.

Native application smoke checks actual language switching, Dutch modal Cancel,
accented Copy/Kerning values, unchanged state/layout and English fallback. The
[translation contract](../docs/TRANSLATION.md) records remaining untranslated scope
and the retained optional gettext callback boundary.

## Paragraph pagination (2026-12-03)

Three pagination captions map to UTF-8 Dutch; authored flags are language-independent and layout never reads GUI translation state.

## Table band commands

Delete row/column and their native menu mnemonic variants ship English IDs with
Dutch translations. Retranslation uses the existing copied menu/ribbon bindings;
no authored text or stable engine identity is translated.

## Preferred table widths (2026-12-04)

Size/Automatic widths ship Dutch captions through the existing copied ribbon
translation boundary. Physical model values, style keys and table identities are
language independent.

## Structural tables (2026-12-04)

Dutch messages cover cell/row/column/table selection, content clearing, distribution, Table Properties, widths/indent, Alternative text/title/description and dimension validation. Stable English message IDs are translated at UI copy boundaries; authored metadata is not translated.

## Shared menu correction (2026-12-04)

Add the missing Distribute columns -> Kolommen gelijkmatig verdelen catalog
entry, shared by ribbon, context menu and property dialog.

## B.1 spanning cells (2026-12-04)

Add Dutch Merge/Split, one-cell selection and dimension validation messages. Existing menu translation and authored-text boundaries are unchanged.

## B.2 (2026-12-04)

Dutch B.2 captions/error guidance cover structure, split and join. The compact join caption fits the native ribbon; semantic behavior still means the compatible following sibling.

## Table ribbon captions and guidance

Translate the compact group/action labels, two-line merge caption and explicit
selection/insertion/deletion/split/join/width tooltips. Existing menu labels remain
shared with the native context menu; captions may shorten text while the tooltip
retains action/scope. Translation changes only chrome, never document data.

## Word reference refinement (2026-12-04)

Translate menu-only selection/deletion guidance, two-line upper-row insertion, Properties and Cell size/column distribution captions. Existing context labels are retained. The toolbar follows Word compact caption conventions without dialog ellipses; tooltips retain scope.

## Vertical cell alignment (2026-12-04)

Translate vertical alignment, Top/Middle/Bottom actions and tooltips, and the mixed-state note. Labels identify cell flow position separately from paragraph alignment.

## Row heights (2026-12-04)

Translate Row height, centimetre input, selected-row scope, exact-overflow explanation, tooltip and validation. Existing Automatic/At least/Exactly translations are reused.

## Table sections 1.2/1.3: sizing and cell geometry

Translate AutoFit, equal rows, fixed/window/content sizing, RTL and individual margin controls. Existing shared native themes remain the only UI style authority.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../docs/ROADMAP.md#tables-table-editing-plan).


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Dutch captions/tooltips/errors cover header count and prefix boundary/fit validation.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Dutch captions/errors cover keep-together, insertion limits, dimensions, stale selection and destructive scope.

## Final table menu consistency

Private insertion preflight errors for column/cell width and unsupported cell page breaks have user-facing Dutch explanations.

## Simple row continuation increment (2026-12-05)

Adds Dutch row-continuation labels, scope explanation and concrete no-fit errors. Translation lookup remains GUI-only; engine errors and persisted model stay locale-independent.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

## Nested continuation increment (2026-12-06)

Dutch Row split help now includes complete nested row groups. Translation keys stay synchronized with table_properties.cpp.

The existing oversized-line error also restores its intended Dutch accented word.
Text IO uses explicit UTF-8.

## Connected span increment (2026-12-06)

Dutch Row continuation help describes all connected rows opting in, matching the updated English key.

## Fragment alignment increment (2026-12-06)

Dutch continuation help now describes vertical alignment per page fragment and retains connected-row/exact-row constraints.

## Tall-row and property increment (2026-12-06)

Adds Dutch chrome/error labels for preferred cell width, mixed split permission, width ambiguity and previous/next navigation. Existing tr() fallback and locale behavior are unchanged.

## Cell options/default margins increment (2026-12-07)

SDK is 0.19.0 and writer is 0.1.14; all static consumers rebuild. Cells support
wrap/fit/inherit-margins policy, tables hold live default margins. Native Options
and Default cell margins subdialogs edit private outer drafts; only outer OK
performs full canonical validation/layout and one expected-revision edit.
Tristate mixed preserves each original owner. Explicit side edits opt out of
inheritance; clearing fields preserves existing values. Inherited margin fields
refresh from the private table draft and are disabled until opting out.
No new widget or application CSS is introduced. Dutch chrome uses existing tr().

Conditional checkpoint v21 stores complete keyed default-margin/option records
with duplicate/unknown/missing/flag validation. Old versions infer inheritance
for default padding and explicit ownership for custom padding. v21 is selected
only when new semantics cannot be represented in the prior profiles. Legacy
v1-v20 byte regressions remain required. Source geometry/inline_scale is not stored.

Host cases cover inherited/explicit/nested policy, source/hit/fit geometry, native
nested-draft Cancel/single Undo and v21 SQLite reopen/malformed booleans. Native
fitting/strict no-wrap are not exact Word spacing/autofit certification; see writer
ADR 088 and QUALITY.md for exact evidence and remaining limits.

The DOCX workflow adds menu labels, dialog texts, status words and the translatable
messages of docx_files.cpp (open/read/write failures, size limit) plus two engine
messages that reach users (invalid package, macro-bearing file). Other engine
messages pass through untranslated, in English.

## Complete current color-picker chrome

The catalog includes Palette colors, contrast filter/help, Current/Hue/Hexadecimal,
RGB range, standard-page instruction, hex validation and rectangular-plane keyboard
help. These match the reusable component's actual English IDs rather than the
older Theme colors caption. Only GUI captions/tooltips/errors change; RGB values,
font formatting and document state are untouched. The native application smoke
opens Dutch text/highlight popups, inspects their actual captions and cancels them
by an outside press while retaining authored state/layout/selection.

## Diagnostic labels (2026-12-08)

Dutch message IDs cover formatting marks and the reported DOCX spacing, columns, inline, numbering, ligature and header/footer features. describe_issues translates only its known English IDs; unknown diagnostics and authored details are retained verbatim. This is scoped coverage, not translation of every importer diagnostic.

## Same-style spacing label (2026-12-09)

The new alinea spacing checkbox has an English source ID and a Dutch label. This does not imply full translation of all remaining importer diagnostics.

## Contextual spacing qualification (2026-12-09)

The separately unsupported legacy table contextual-spacing switch also has a Dutch diagnostic heading.

## Hyperlink labels (2026-12-09)

English menu/dialog/error IDs have Dutch labels for insertion, editing, removing, opening and address copying. URI/text values are authored data and never translated.


## Single-level lists (2026-12-09)

List command labels/tooltips and missing-previous-list errors have Dutch catalog entries. Counter patterns and authored text remain document data, never translated.


## Explicit ligature policy (2026-12-09)

The OpenType section, ligature selector and category combinations have Dutch labels. Authored Word tokens and document text are never translated.

## Note policy/appearance increment (2026-12-09)

The Dutch catalog adds labels for bounded DOCX note format, start, restart,
position, property and alias diagnostics. Existing tr ownership and fallback
behavior remain unchanged; no language-dependent engine text is introduced.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Adds Dutch labels for note navigation. Existing English source IDs, copied menu labels and catalog lifetime remain unchanged.


Dutch labels/errors cover local control value editing, displayed text, explicit YYYY-MM-DD dates, invalid calendar values and declared-choice validation.

The table-interaction increment adds Dutch pen/style/weight, border-option and
no-border captions. Existing border scopes, shading and dialog labels are reused
by both the ribbon and context/dialog workflows. Authored content is unchanged.

The floating-table increment adds Dutch Text wrapping/Around labels; the toolbar reuses existing command/font/palette translations and refreshes copied menu captions on opening.

Cell margins... has the Dutch caption Celmarges...; the existing shared inheritance
label is reused in both Cell properties and its Options child.
