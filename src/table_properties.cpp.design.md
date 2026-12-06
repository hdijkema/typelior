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
See docs/TABLE-EDITING-PLAN.md for the capability matrix and current evidence.

Preferred-width unit selection explicitly starts at centimetres. Clearing a
pending Cell request restores the prior automatic-width policy without a model
edit. Enabled OptionalNumber fields reapply the existing shared stylesheet to
refresh child input ink. No application CSS or new control class is introduced.
