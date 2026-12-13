# Canonical checkpoint/SQLite behavior scenarios

Create a synthetic graph including table cells, linked frames, bookmark/field,
soft LF, style and tab values. Encode/decode/re-encode equality verifies all current
fields. RecoveryStore is then exercised against unique explicit build-tree paths:
coalesced writes/flush, saved revision, independent reopen, stale writer rejection,
retention requests, uncommitted transaction rollback, corrupt-head fallback and
resuming after fallback. Foreign schema and truncated payloads reject.

No application data is used. This test closes an uncommitted connection; the actual
abrupt-process interruption and application restart are separately exercised by
application.py. OS disk-full/power-loss tests and encrypted persistence remain open.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

The optional --previous-checkpoint mode opens a preserved synthetic SQLite file
read-only and compares re-encoded canonical payload against exact bytes captured
with the pre-extraction binaries. This checks namespace/repository migration
compatibility without rewriting the fixture or accessing normal recovery data.

## Edited table checkpoint recovery

An isolated editable-table.sqlite scenario inserts a 2x2 table through TextEditor,
edits a cell into two paragraphs including UTF-8 cafe-accent text, flushes and reopens
the store, edits the restored final paragraph and flushes with the recovered CAS
sequence. It checks all four cells and exact final text. Tables/stories already
belong to payload v1; no schema/encoding change is introduced. The frozen 1,389-byte
pre-extraction fixture continues to verify exact compatibility.

## Pixel resource persistence

An isolated image-resource.sqlite fixture stores a two-pixel RGBA image containing
partial alpha and nondefault twip geometry, reopens it and compares exact dimensions,
bytes and geometry. Codec checks verify conditional v2, exact re-encoding, truncated
pixels/unknown-version rejection and v1 again after resource removal (v2 after undo).
The existing full graph and frozen pre-extraction fixture remain exact v1. No image
layout or native clipboard support is implied by this resource roundtrip.

## Grown table recovery

The edited-table fixture now inserts a row and column before flushing, expanding
2x2 to 3x3. It then reopens, edits the original cell by its retained paragraph ID
and flushes again. This verifies stable identities through membership changes and
existing v1 encoding. The separate frozen pre-extraction bytes remain unchanged.

## Nested recovery

The grown 3x3 fixture now also inserts a 1x1 inner table and Nested recovery text.
After reopening/editing/flushing, both table identities, outer membership, original
cell text and inner text must remain. Existing v1 topology encoding already stores
these relationships, so no schema/version or frozen-fixture change is needed.

## Expanded Home style values

The full-graph synthetic fixture now includes a named Heading 1 style, Liberation
Sans family, 14.5 pt size, bold/named character origin, tabs and hanging indent.
Existing codec/reopen/background-publication comparisons retain these exact fields.
No payload field/version is added. The separate frozen pre-extraction fixture still
must re-encode to its exact original bytes.

## Styled checkpoint qualification

The complete synthetic graph now includes a Mono-sized direct text span over a
Sans paragraph default, exercising v3 through background save/reopen, prefix edits,
retention, corruption fallback and exact re-encoding. An image-only fixture remains
v2, an image-free/no-span state remains v1, and a combined image+styled-text fixture
roundtrips v3 exactly. The frozen pre-extraction v1 check is unchanged. No normal
user recovery, password/patient data or operating-system clipboard is accessed.

## Managed styles, SDK 0.3

A combined image/direct-span/named-definition state roundtrips v4 exactly and truncated style links reject. Existing v1/v2/v3 expectations remain unchanged. Actual application recovery now stores a linked Normal style as well as a bold span.

## Compact Font group and appearance

v5 appearance roundtrips exactly with no named styles and with inherited
definitions/usages. Truncation rejects. Immutable historical SQLite/payload fixtures
still prove exact prior v1 bytes. These tests never open the user's recovery.

## Font tab and effect delivery (2026-12-01)

The existing v1-v5 exact roundtrips remain. A v6 fixture exercises authored
defaults/spans/named styles, extended underline color/pattern and optional false flags,
byte-exact re-encoding and truncated-extension rejection.
The v6 snapshot also passes through the actual background SQLite store, flush,
close and independent reopen, with byte-exact payload comparison.

## Book character typography (2026-12-02)

v7 extends the existing v1-v6 fixtures with signed condensed tracking, scale, raise and explicit kerning values across spans and inherited definitions. Byte-exact encode/decode and actual isolated SQLite flush/reopen retain every value; truncation rejects. No user recovery or patient/key files are opened.

## Paragraph/architecture increment (2026-12-02)

v8 fixtures cover definition/paragraph spacing, explicit default single, byte-exact decode/re-encode, isolated SQLite publication/reopen and truncation rejection. Exact v7 bytes remain qualified along with the frozen older fixtures.

## Paragraph pagination (2026-12-03)

v9 cases test resolved/inherited flags and explicit false, exact codec/SQLite reopen, Undo back to v8, Redo, truncation rejection and exact legacy v8 re-encoding.

Undo/Redo publish deliberately new revisions. Exact authored-payload comparisons
normalize only that revision field before comparing against saved v8/v9 bytes;
all authored state, IDs and encoding remain part of the assertion.

## Table band recovery

A separate synthetic nested table is reduced by column deletion. Its existing
payload version remains unchanged; SQLite flush/reopen must match exact current
bytes. A decoded checkpoint remains independently editable. Persisted Undo restores
both nested tables and original cell IDs, and persisted Redo matches the current
checkpoint (whose revision intentionally advances). Only the explicit test directory
receives table-band-removal.sqlite; no user recovery path is opened.

## Preferred table widths (2026-12-04)

Preferred widths select v10 and roundtrip byte-for-byte, flush/reopen through an
isolated SQLite store and persist Undo/Redo. Truncation and a padding-only malformed
width reject. Automatic-table/v9 payloads retain exact historical bytes; old fixture
hashes remain untouched. Only the explicit synthetic artifact directory is used.

## Structural tables (2026-12-04)

A synthetic isolated property document exercises conditional v11 UTF-8 metadata roundtrip, SQLite flush/reopen, Undo to defaults and truncation rejection. Earlier fixture hashes and exact v1-v10 profiles remain checked. No user recovery store is opened.

## B.1 spanning cells (2026-12-04)

A synthetic v12 fixture exercises exact encode/decode, SQLite reopening, split/refinement persistence and Undo, plus truncated/zero-span rejection. Existing v1-v11 assertions/hashes remain intact. Test-local identifiers avoid shadow warnings.

## B.2 (2026-12-04)

Existing conditional v12 fixture now refines vertical coverage into horizontal bands, splits the table, reopens SQLite and joins again. Exact bytes/topology and restored lower ID after Undo are checked. Only explicit build artifact paths are used.

## Vertical cell alignment (2026-12-04)

Synthetic isolated v13 codec/SQLite reopening checks retain center/bottom, persist Undo, preserve older all-top byte profiles and reject malformed/truncated enums. User recovery databases are never used.

## Row heights (2026-12-04)

Synthetic isolated conditional v14 codec and SQLite reopening preserve row rules/values and Undo. Earlier profiles roundtrip unchanged; truncation and zero exact heights reject.

## Table sections 1.2/1.3: sizing and cell geometry

Synthetic v15 codec and isolated SQLite reopening verify margins/percent/RTL and prior-byte preservation, including truncation rejection.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan).


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

v18 isolated SQLite reopening, Undo, exact roundtrip and malformed header tail/count/ID checks complement unchanged default historical profiles.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

v19 exact codec/reopen/Undo and malformed count/ID/bool/truncation remain isolated from user storage.

## Simple row continuation increment (2026-12-05)

Adds conditional v20 byte-stable roundtrip, isolated RecoveryStore reopen/Undo and malformed/truncated/unknown/count/boolean rejection. Earlier fixture profiles remain checked.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

## Cell paragraph links

The mixed-table v20 fixture also contains a cell keep-next paragraph and a successor. Reopen asserts the authored cell link, with no format migration or extra row-level state.

## Nested continuation increment (2026-12-06)

An isolated nested-split fixture combines outer allow_split, child headers, exact child row heights, explicit widths and text. It checks full v20 byte identity after reopen and atomic Undo. Existing malformed/legacy fixtures remain unchanged.

## Connected span increment (2026-12-06)

The isolated nested v20 fixture also merges its two parent rows and enables both permissions; reopen must retain canonical spans plus nested content/width/header/height fields. Atomic Undo remains checked.

## Fragment alignment increment (2026-12-06)

The isolated v20 parent-span/nested fixture now also stores bottom alignment and checks it after reopen. Existing format and atomic Undo are unchanged.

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

## Placement/corpus increment (2026-12-07)

The floating-placement increment creates a table-containing text frame, moves it through the public command, flushes/reopens an isolated SQLite store and compares exact checkpoint bytes with the live checkpoint. One Undo recovers the original frame. This reuses existing object fields without adding a payload version.

## Shared resources and paragraph appearance (v38)

Two independent image placements share one borrowed source resource before validated admission. Admission must clone it once, recovery must keep internal sharing, and an isolated background SQLite publication must reopen byte-identically. Optional false/true named-style spacing overrides, automatic fill and direct RGB fill coexist in the payload. Targeted mutations reject self/dangling image references, unknown paragraph identity, nonboolean flags and invalid RGB. Existing historical byte/format checks remain unchanged.


## Responsive automatic recovery (2026-12-13)

Automatic captures remain coherent and coalesced in one pending slot. The worker
waits for 500 ms of quiet input or a one-second maximum pending age, then serializes
and commits outside the mutex. Continuous typing therefore cannot postpone
recovery indefinitely or generate an uninterrupted stream of full-document writes.
The bound is to the start of serialization, not to disk completion. A crash may
lose the pending interval plus in-flight storage work. Explicit flush publishes an
urgent serial and wakes the worker immediately; teardown also bypasses bundling
and drains the latest pending revision. On-disk format, retention, checksum/stale
writer guards and error reporting remain unchanged. Tests cover sustained input,
bounded transaction count, urgent flush and teardown drain using isolated paths.
