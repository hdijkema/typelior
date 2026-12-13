# Native table property workflow and context menus

## Responsibility and boundaries

Application-level composition of existing FLTK/CSS/SVG/OptionalNumber/tristate
controls. Engine owns geometry, validation, stable IDs and atomic history; writer
owns source selection, viewport and embedding callbacks. No new widget, local CSS,
clipboard provider, engine persistence field or duplicate layout rule is added.

## Data and control flow

Application::table_properties_dialog captures a checkpoint, selected owners and
logical row/column range. Rendered table extent comes from the first ordinary
LayoutRow once; repeated headers and continuation cells must not multiply it.
properties creates a private modal draft with Table, Row, Column, Cell and
Alternative text tabs. Dialog-owned controls/callback functions live on that
modal stack. Work remains on the GUI thread.

Table controls cover automatic/cm/percent grid sizing, alignment/indent, RTL and
keep-together. Column controls cover indexed/selected widths, distribution and
bounded Previous/Next navigation. Row controls cover auto/minimum/exact height,
leading header count, per-row split permission and Previous/Next. Selected scope
loads aggregate values: differing rules show Keep existing, differing heights
are empty and split permission is a gray dash. Changing scope alone writes no
property. Explicit values change only that property; Keep existing/empty/mixed
restores that property's original per-row values. Other row properties survive.

Cell controls cover preferred cm/percent width, top/middle/bottom alignment,
horizontal/90/270 direction and four independently optional margins. Common
widths are read from the resolved grid; mixed widths are empty. A width edit
chooses fixed grid sizing. cell_column_widths deduplicates selected column spans,
scales covered columns and validates a private result. Cm edits may change the
total table width and leave uncovered columns fixed; percent edits preserve the
table total and redistribute uncovered columns. The percentage is a one-time
operation against current resolved width, not persisted per-cell relative data.
The shared grid intentionally affects corresponding columns in other rows.
Unequal overlapping selected spans reject with a clear error instead of last
writer wins. Table/column actions supersede a pending Cell width edit.

## Commit, cancellation and errors

OK validates widths/heights/headers/properties and applies all changes to an
isolated checkpoint Document, then runs canonical layout. Only a valid candidate
returns to the host for one expected-revision edit. Cancel publishes nothing;
validation errors keep the draft editable. No stale snapshot is silently merged.
Empty margins preserve each owner's original side; no nested owner is implicitly
included. Authored fields use existing conditional recovery profiles unchanged.

configure_table_context composes native cursor/caret-anchored menus, shared CSS
and pinned SVG artwork. Host replacement callbacks remain supported. Split cell
dimensions use a private dialog and the same preflight/history boundary.

## Verification and limits

ui/table_selection drives real modal controls, mixed-state no-op, explicit selected
row changes, cell width OK/Cancel and single-command Undo. Model-only cell_widths
tests cover merged spans, percentages, rounding, deduplication and rejected overlap.
Layout/PDF/native flow tests cover the underlying geometry; no new Word parity
is implied. Independent row-specific cell grids, no-wrap/fit-text, inheritance
from table-default margins, floating placement and full DOCX mapping remain open.
See [table chapter](../docs/ROADMAP.md#tables-table-editing-plan) for the capability matrix and current evidence.

Preferred-width unit selection explicitly starts at centimetres. Clearing a
pending Cell request restores the prior automatic-width policy without a model
edit. Enabled OptionalNumber fields reapply the existing shared stylesheet to
refresh child input ink. No application CSS or new control class is introduced.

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

Private margin refresh evaluates each original owner against the current draft
inheritance/defaults and aggregates only common sides. An explicit opt-out is
materialized before the table-default change in both preflight and final commit,
so a later default edit cannot change sides already shown as explicit. Side edits
then apply after new defaults, affecting only their requested sides. The native
regression checks an untouched explicit side as well as edited/default top values.

## Coordinated context hooks (2026-12-09)

configure_table_context first installs the independent content/link hook, then retains existing table actions. A body/link context can be handled before cell fallback; ordinary nonlink cells keep the complete table menu. Presentation stays in fltk-css.

## Cell-split preflight latency (2026-12-13)

The accepted split still builds/validates a detached checkpoint, applies the
proposed split privately and only commits after successful full pagination.
Its layout now uses LayoutSession::preview, retaining the session's immutable
font/options generation and exact natural measurements. The expected-revision
commit, Cancel, failure loop, ownership and Undo behavior remain authoritative.
There is no application-owned layout cache or second table model. Candidate
admission, general validation and the committed worker still process the complete
document; the next structural optimization must address those measured phases.

## Toolbar/context composition
`configure_table_context` wires the writer's optional table-toolbar hook to the independent host `table_toolbar.cpp` module. The existing context menu still owns its full command list, generic CSS/menu icon behavior and cursor-relative popup placement. Toolbar presentation never substitutes for the context menu.

The Table tab also exposes None/Around text wrapping. Around creates the bounded margin-relative profile; None clears placement and returns the same source block to ordinary flow. Existing placement values survive unrelated property changes. Non-body tables disable this option. Outer private candidate preflight and one accepted edit retain normal Cancel/Undo behavior.

## Direct margin inheritance control
The Cell tab exposes the existing Same margins as the whole table tri-state
checkbox next to the margin section, sharing CellDraft with the Options child.
sync_inherit updates control state and enabled fields; choosing inherited clears
private numeric requests. A definite side edit in a mixed selection opts selected
cells out of inheritance; unchanged sides remain individually effective through
the existing engine set_cell_options freeze behavior and optional apply_margins.
Cancel publishes nothing; OK uses the existing single revision-checked edit.
No new engine property or duplicate margin model is introduced.
