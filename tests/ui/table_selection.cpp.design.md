# table_selection.cpp (native application tests)

A private Application fixture runs after column-resize proof against the existing
synthetic two-by-two table. It exercises ribbon row/column/table commands, TSV and
non-authoring selection; actual left/top/corner gutter events; replacement context
hooks through right-click and Menu key; and the real host popup with timed Escape.
Callbacks receive stable owner/range IDs. Native clipboard is never read/written.

The properties probe edits automatic/physical width, alignment and title in the
actual modal window. It captures all three pages when requested, verifies one Undo
restores canonical width/properties, then checks Cancel preserves snapshot identity.
Timers are removed before callback contexts leave scope, and saved FLTK event
globals are restored. Captures use test-owned windows only. This regression boundary
is not a complete physical input/DPI/accessibility or multi-window stress campaign.

The host alignment/font actions are also exercised across the whole grid and
undone. A pending-layout probe verifies distribution is a safe no-op until current
geometry exists. Captures drain native events and request a full modal redraw
before reading each tab, so first-paint timing does not yield blank evidence.

## Shared menu correction (2026-12-04)

The actual popup probe now moves its test-owned window to a nonzero screen
origin and checks menu position against mouse/caret anchors (within native frame
tolerance), for both input paths in light and dark mode. It preserves/restores
root event coordinates as well as local input globals. Dutch menu captures and
spacing assertions require the shared 10px row/8px item-padding contract; the
visible popup height catches silent fallback to compact native defaults. Captures
use drained/redrawn native windows. No user window/clipboard is controlled.

## B.1 spanning cells (2026-12-04)

Drive actual host merge, readonly rejection, split modal Cancel/OK and two-step Undo. Assert current spanning geometry and original owners. Optional capture records the actual selected merged cell; existing context anchors, properties and selection tests remain.

A native drag beneath a spanning owner verifies unit-column resolution, no
drag-time publication, preserved merged extent and one Undo on release.

## B.2 (2026-12-04)

Add six actual split/join cycles in two test-owned native views, keeping the second view host callback disabled during scripted dispatch so focus events cannot change the active fixture command target. Check readonly split/join, independent selection ownership, Undo/Redo and subsequent row edits. Dispose only that window; no OS clipboard/user apps. Full physical input/DPI/platform stress remains open.

The native campaign additionally creates a leading nested table with a horizontal merged cell, repeats split/join three times in both views and undoes all seven fixture edits to recover the outer document. It never writes the user recovery path.

## Compact ribbon selection menu

Resolve the actual native menu through its stable English tooltip in the synthetic
fixture, invoke its four real item callbacks and require the expected cell/row/
column/table scope without a document revision. The remaining context/property/
shared-window/history tests are unchanged. Existing ribbon SplitButton owns native
popup/cancellation/keyboard behavior; no new widget test framework.

## Word reference refinement (2026-12-04)

Open both real menu-only primary actions and cancel their actual native popup with Escape. Require snapshot identity to prove that opening Delete never removes content. Optional captures record the actual selection/deletion popups. Existing selection item scope checks remain. Repeated body/nested shared-window joins now invoke the real split-table arrow item and prove it stays reachable when splitting row one is disabled.

## Vertical cell alignment (2026-12-04)

Exercise actual ribbon callbacks, native Cell property draft/OK/Cancel and single-Undo restoration, mixed/shared canonical state and read-only rejection. A taller sibling makes movement observable while borders stay identical; synthetic fixture edits are undone. Optional captures use the owned smoke window only.

## Row heights (2026-12-04)

Actual native Row property controls combine row/cell/table changes in one Undo; Cancel retains the snapshot. Exercise exact row geometry and readonly command rejection, and the actual ribbon entry opens Row. Existing selection/topology/shared-view campaigns continue.

Native checks also cover a hidden-caret keyboard context staying in its exact row, mixed plain-OK preservation versus explicit scope application, and enabled numeric input paint after an automatic-to-minimum switch.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan).


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.


Direction probes accept both rotations through actual Cell controls, check private
draft/Undo/Cancel/readonly, use up/down along text and left/right across centered
multiline columns, and optionally capture the dialog and native document. Across
movement retains physical inline position, so it need not land on the first byte
of a differently centered target line. All text is synthetic.

## Repeated header increment (2026-12-05)

Native private Row draft changes header count, verifies one Undo restores it, while existing Cancel/read-only/stale guards remain.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

Both the row-height and header-count ribbon SVG actions must open the Row page;
Cancel preserves the exact snapshot for either entrypoint.

## Table flow and insertion increment (2026-12-05)

Native keep-together checkbox authors beside other properties and undoes/cancels atomically.

## Contextual design and native icons

## Contextual table design and menu images

Table layout and Table design are separate contextual pages, both hidden outside
cells. Layout keeps structure, sizing and cell alignment. Design hosts the shared
border/shading/header dialogs, five existing table presets and six appearance
flags. Native choice/check callbacks author one revision-checked property edit;
readonly is inert and Undo restores canonical and control state. These appearance
flags are independent of actual repeated-header count. No new engine property is
needed for these existing styles.

Table context SVGs use fltk-toolbar MenuIcons after complete submenu construction
and CSS application. Resolve final indices by command ID, since inserting children
into an earlier submenu shifts later numeric positions. The adapter preserves
original CSS text label type, native shortcuts/checks, and restores FLTK caption
ownership before cleanup. Use the source window screen for DPI, not monitor zero.
No application-specific ribbon CSS or custom menu painter is introduced.

Floating formatting toolbar and a live draft table preview remain open; the shared
style selector is currently a native choice, not a Word-style preview gallery.

The fixture restores its original ribbon page before returning, checks selected
row/column counts in the deletion dropdown, and opens header settings from the
actual Design page. This avoids leaking test chrome state into later narrow tests.

## Final table menu consistency

Assert root menubar and ribbon deletion both expose selected row/column counts.

## Simple row continuation increment (2026-12-05)

The existing native private-property acceptance/Cancel/readonly test sets split permission and verifies it alongside height in one history edit. This does not claim nested row splitting.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

## Tall-row and property increment (2026-12-06)

The real modal campaign now asserts mixed rule/height/split display and plain OK preservation, explicit selected-row edits, tristate state setters and Cell preferred-width OK/Cancel/Undo. Uses only synthetic host state.

Final cases also switch scope off/on without changing mixed source, restore
edited values through Keep existing/mixed, clear a pending cell request back to
a no-op, exercise default cm and explicit percent units, and inspect total width
on a three-page minimum-height table with repeated headers. Control lookup treats
OptionalNumber's parent group as the actual labelled control rather than skipping
it merely because it owns child widgets.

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

The final ordering regression opts out, edits table defaults, then changes one
explicit side. Untouched explicit sides must retain the pre-dialog visible values;
Cancel and one Undo still preserve the complete original policy/default set.

## Rotated navigation diagnostics (2026-12-07)

The full nested-row qualification encountered an intermittent across-axis rotated-line assertion. Failure-only diagnostics retain the key/modifier state, source offset and each shaped line's physical rotation/bounds/visible clip. They do not retry an event, relax an assertion or change production behavior. The first instrumented focused run passed; that alone does not establish a cause or a production fix. See QUALITY.md for the retained original failure and final campaigns.

## Rotated smoke correction (writer 0.1.16)

All orientation arrows now use complete NativeEvents::key payloads. Cross-line
navigation additionally asserts identical source snapshot before checking the
caret. The diagnostic checks for absent current geometry before printing lines;
it cannot crash while reporting another failure. Original next-line assertions
and time limits are unchanged. The separate installed viewport regression adds
controlled stale-text/composition and repeated two-window/zoom cases.

## Compact auto-row navigation qualification (SDK 0.22.2)

Cross-axis arrows now assert the actual second visible column's byte interval,
read from current canonical geometry. Compact auto rows may wrap First before
its authored LF, so offset >=6 incorrectly rejected correct navigation to offset
2. The complete event, unchanged snapshot, reverse/selection and failure-only
diagnostics remain. No production key behavior was changed by this correction.

## Direct table design ribbon controls

The native application campaign configures real pen controls without an edit,
invokes the real outside-border menu callback, verifies canonical style/width/color
and retained row scope, applies fill through the actual color callback and checks
unselected cells. Explicit no-border removal, one-step Undo and read-only callback
rejection share the production command path. Existing dialog Cancel/pattern/style,
context replacement and shared-view topology qualification remain in the campaign.

An actual corner click opens the real host modeless toolbar without a source revision; invoke its actual Bold callback over the whole selected table, verify target/changed source, and Undo. An optional artifact captures the toolbar itself. This complements generic popup routing and installed writer gesture contracts.

## Direct and mixed margin workflow
Native modal callbacks reach the visible inheritance control without a child
dialog. Inherited fields disable, opting out enables them, one top-side edit
retains all other effective table defaults, and unselected cells remain unchanged.
Mixed inherited/explicit cells retain their individual untouched sides. Drafts
never publish before OK; Cancel and one Undo preserve source. The probe restores
its preceding selection after its temporary fixtures, keeping later percent-width
assertions meaningful. Optional .cell-margins.png captures the actual dialog.
