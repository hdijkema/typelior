# Explicit bounded checkpoint schema v1/v2/v3

Encoder writes fixed little-endian 64-bit numbers, checked UTF-8 byte strings and
explicit authored fields. Signed twips use their 32-bit bit pattern within a
64-bit slot; no struct padding, pointer, enum representation or native size_t is
persisted. Field order is the versioned schema, beginning with format/version,
allocator frontier, revision/page and canonical registries.

Decoder bounds reads before allocation: 64 MiB payload, 8 MiB strings and 100,000
entries per list. It checks booleans/enums and rejects trailing bytes. A temporary
Document invokes the complete restore validator and deep ownership boundary before
a checkpoint escapes. Unsupported future fields require a new schema version.

FNV-1a has deterministic wraparound uint64 arithmetic. It catches accidental payload
damage but provides no authenticity/security promise. Typelior's recovery scenarios
roundtrip the complete current graph and reject truncation/corrupt latest records.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Conditional payload v2 for decoded pixels

Without character spans, encode_checkpoint counts resource-bearing objects. With
none it emits byte-identical v1; otherwise it writes version 2 and appends a resource
count after fields. With spans it uses v3 as described below. Each
record contains owner object ID, width, height and length-prefixed binary RGBA8.
Encoder::blob checks the remaining total 64 MiB budget before appending; the string
limit is separate. Raw pixels are not UTF-8 strings or native C++ structures.

Decoder accepts versions 1, 2 and 3. Its dimension method validates before narrowing;
blob bounds a borrowed input span before ImageData copies it. Missing/duplicate/
non-image owners reject. ImageData checks multiplication, dimensions and exact byte
length; Document import independently owns and validates the whole recovered graph.
Truncation, unknown versions and trailing bytes reject. Image-free states continue
using v1 after a previously illustrated document removes its final resource,
provided no character spans remain.

Raw decoded pixels deliberately avoid a core decoder dependency; compressed source
preservation, color profiles, large-image limits and storage compression are later
decisions. The existing 64 MiB total checkpoint cap still applies, including metadata;
several images or one maximum-size resource can exceed it and saving reports an error.

## Sparse character-span section

encode selects v3 only when a paragraph has nonempty direct spans. The existing
base graph field order remains unchanged; v3 always includes the v2 image count/
resources, followed by styled paragraph count, owner IDs and ordered spans with
byte extents/family/size/B/I. No native struct layout or pointer is serialized.
decode >=2 reads image resources; v3 additionally reconstructs owned paragraph
copies and rejects missing/duplicate owners and empty span records. Document import
checks canonical order, UTF-8 extents, valid values and coalescing before publication.
Original bounded counts/strings/64 MiB limits and checksum apply unchanged.

Legacy no-span v1/v2 bytes remain stable, including the frozen 1389-byte fixture.
New v3 retains both styled text and image resources. Old readers do not support v3
and may reject/fall back under their old recovery policy; do not use older binaries
to edit newly styled recovery documents. This is not a promise of forward reading.
No SQL table/schema or patient/ZC4 format is changed by this Typelior host codec.

## Managed styles, SDK 0.3

Payload v4 is conditional on a nonempty definition registry. It retains v1 graph/v2 resources/v3 spans (possibly empty), then definition IDs/keys/names/base/next and per-property presence/value data, followed by paragraph links and explicit page-break override flags. Readers accept v1-v4; legacy bytes stay exact without definitions. Duplicate/unknown links, bad flags/counts and graph/cache inconsistency reject before publication. SQLite schema is unchanged; old readers cannot read v4.

## Compact Font group and appearance

Select v5 only when defaults/spans use appearance or definitions explicitly specify
it. Emit the previous v4 profile, then appearance by paragraph/style identity with
exact span counts. Legacy-only content retains exact v1-v4 encoding. Decode accepts
an empty v5 style registry, checks complete/unique owners, enum/color/count bounds
and truncation, then validates the whole graph. No native structs are serialized.

## Font tab and effect delivery (2026-12-01)

Conditional payload v6 extends each v5 appearance record with underline color and seven
effect flags, and each named definition with optional counterparts. Extended underlines
trigger v6 as well. v1-v5 remain readable and legacy-only documents retain their
previous byte profile; explicit false definitions are not dropped. Decoder bounds enum
values by payload version, validates RGB/counts/identities/flags, then imports through
the complete engine boundary. SQLite schema is unchanged; older apps reject v6 safely.

## Book character typography (2026-12-02)

The encoder detects any nondefault resolved typography or present optional definition property, including explicit zero/default. Conditional v7 extends each v6 appearance record with signed scale/tracking/raise, enum kerning and signed threshold, plus presence/value counterparts for definitions. Decoder accepts v1-v7, validates through engine import and rejects malformed/trailing data. Legacy-only documents retain exact v1-v6 writing; SQLite schema is unchanged.

## Paragraph/architecture increment (2026-12-02)

Conditional v8 extends the complete v7 scaffold with all resolved paragraph LineSpacing values and optional definition values keyed by stable owner IDs. Counts/duplicates/enums/truncation reject before full engine import. Earlier v1-v7 encodings remain exact and SQLite schema is unchanged.

## Paragraph pagination (2026-12-03)

Conditional payload v9 extends the entire v8 profile with resolved pagination booleans per paragraph and presence/value pairs per named style. Stable IDs, complete unique owner sets, valid booleans, truncation and trailing bytes are checked before engine import. Explicit false is retained. Documents without pagination properties keep their exact v1-v8 byte profile; SQLite schema is unchanged. Earlier apps reject unsupported v9 safely.

## Preferred table widths (2026-12-04)

Conditional v10 extends complete v9 with a counted, unique owner-ID width record
for every table. Nonempty preferred widths select v10; automatic-only documents
keep exact v1-v9 profiles. Decoder checks completeness, unknown/duplicate owners,
column counts, integer bounds, truncation and final canonical structure validation.
No SQLite schema changes; old readers reject v10 rather than discard widths.

## Structural tables (2026-12-04)

Conditional v11 extends the complete v10 profile with one owner-keyed TableProperties record per table. Alignment/indent/title/description are retained exactly and validated through engine import; incomplete, duplicate, malformed and truncated data reject. Defaults keep exact earlier v1-v10 profiles; SQLite schema is unchanged. Earlier applications reject v11. Transient structural selections are never serialized.

## B.1 spanning cells (2026-12-04)

Conditional v12 extends complete v11 with a complete unique table-owner span set. Each nonempty extent list is parallel to unique cells; bounded coordinate scalars are decoded separately from record counts, then full engine coverage validation rejects gaps/overlaps/zero extents. Older v1-v11 profiles remain exact when no spans exist; SQLite schema is unchanged.

## Vertical cell alignment (2026-12-04)

Non-top cell alignment selects conditional payload v13, appending one (cell StoryId, enum) record for every cell after complete v12 scaffolding. Decode requires the exact cell set, unique known owners and valid enums, then validates the graph. All-top v1-v12 byte profiles remain unchanged. SQLite schema is unchanged; older readers explicitly reject v13. Background persistence receives the same immutable snapshot.

## Row heights (2026-12-04)

Nonempty authored row metadata selects conditional v14 and complete v13 scaffolding. Append all table IDs and optional complete per-row rule/value sets. Reject unknown/duplicate tables, count mismatch, invalid rules/values and truncated input before publication. Canonical automatic rows retain earlier byte profiles; SQLite schema and background snapshot ownership are unchanged.

## Table sections 1.2/1.3: sizing and cell geometry

Conditional v15 extends complete earlier scaffolds with unique complete table percent/RTL records and cell margin records. Canonical defaults retain old byte profiles. Decode rejects unknown/duplicate IDs, count mismatches, bad/truncated values and validates the whole graph. SQLite schema is unchanged.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../docs/ROADMAP.md#tables-table-editing-plan).


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Conditional v18 appends complete unique table-ID/header-count records to v17. Count zero retains historical exact bytes; decode validates the whole graph. Schema unchanged.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Conditional v19 extends complete v18 with full unique table-ID/keep booleans. False defaults retain historical exact bytes; decode validates counts, IDs, bool and canonical graph.

## Simple row continuation increment (2026-12-05)

v20 appends complete unique table-ID/row-count/split booleans after the complete v19 scaffold. False defaults retain old byte profiles. Decode rejects missing/duplicate/unknown sets, bad counts/booleans and trailing bytes, then validates the complete imported graph. No SQLite schema changes.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.

Decode also preserves an absent default row-height vector in independent tables
when a different table requires v20. The complete boolean set is validated first;
only a nondefault flag or existing vector needs row storage. A two-table recovery
fixture verifies exact byte roundtrips for this mixed profile.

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

## Conditional outline extension v22 (2026-12-07)

Select v22 only when a resolved paragraph outline is not body level 9, or a named
style has an authored outline optional (including explicit 9). It extends the
complete v21 scaffold. Append a complete paragraph count followed by unique
paragraph-ID/outline records; append a complete style count followed by unique
style-ID/presence/optional-outline records. Values are bounded 0..9. Counts,
unknown/duplicate/missing IDs, flags, truncation and trailing bytes are rejected
before a validated Document can escape. Immutable paragraphs are copied on decode.

Earlier profiles decode with body/default or absent inheritance. Documents not
requiring outlines retain exact v1-v21 bytes. SQLite schema/user_version and CAS
policy do not change. No font resources, widgets or derived geometry are stored.
The model DOCX workflow covers inheritance, explicit body override, Undo, exact
re-encoding and malformed outline rejection.

## Conditional contextual payload v23 (2026-12-09)

contextual_spacing selects v23 when any resolved paragraph is true or any definition authors true/false. All prior extension blocks are emitted first, followed by complete ID-keyed paragraph booleans and definition presence/value pairs. Decode checks counts, IDs, duplicates, boolean values, truncation/trailing data and canonical style-cache consistency before publication. Old payloads decode false/absent. Documents without the property retain their previous byte profile; SQLite schema is unchanged. Older applications reject v23 explicitly.

## Conditional hyperlink payload v24 (2026-12-09)

Links select v24, emitting all prior extension blocks then complete paragraph-ID link arrays with bounded scalar offsets and UTF-8 target/tooltip strings. Decoder rejects missing/duplicate/unknown IDs, outside ranges, noncanonical spans, truncation and trailing bytes before canonical publication. Empty-link documents keep their prior byte profile. SQLite schema is unchanged; old binaries reject new payloads explicitly.


## Single-level lists (2026-12-09)

Conditional v25 extends v24 with complete ListDefinition records and unique per-paragraph membership. Earlier blocks are forced when necessary, preserving decoder order. Counts/kinds/start/IDs/references/patterns validate before publication; truncation/trailing bytes reject. List-free states retain their exact prior profile and SQLite schema is unchanged.


## Explicit ligature policy (2026-12-09)

Conditional v26 extends the complete v25 blocks with per-paragraph default/character-span masks and per-style presence/value records. Enabling v26 forces prior extension blocks, even when their arrays are empty. Counts/order/unique IDs/enums validate before canonical publication. Old payloads decode with font_default and old unauthored states retain their exact prior bytes; SQLite schema/worker CAS are unchanged.

## Endnote ownership increment (2026-12-09)

SDK 0.27 / writer 0.9 append distinct endnote object/story roles while retaining
all historical enum values. Existing collapsed-bookmark ownership, text editing,
structure deletion, live ranges and Undo remain authoritative. Validation requires
a matching note role and forbids floating placement. Typelior selects checkpoint
v27 only for endnotes, widening enum admission only at that version; v1-v26 bytes
and note-free documents keep their previous profile. DOCX, numbering, layout and
native note navigation remain explicit later gates; no file admission is added.
See ADR 103 and the synthetic typelior-endnote-model regression.

## Atomic inline note references (2026-12-09)

Managed inline note references select conditional v28 and all preceding blocks.
A final count/unique-note-ID list marks ownership explicitly; the placeholder alone
is not enough. Decoder rejects unknown/duplicate/non-note IDs, malformed markers/
anchors through canonical validation, truncated/trailing data and older versions.
Unmanaged notes/ordinary text retain v1-v27 byte profiles. SQLite is unchanged.

## Note policy/appearance increment (2026-12-09)

Nondefault NoteSettings select conditional v29 and force all preceding blocks.
The eight trailing unsigned values encode each kind's format/start/restart and both
placements. Decode bounds enums and positive unsignedShort starts before canonical
Document validation. Default policy retains former v1-v28 byte profiles and the
SQLite schema/worker contract does not change.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Optional explicit note markers select conditional v30 and force preceding v29 blocks. The trailing unique managed-note-ID list stores every resolved CharacterStyle field plus gap with symmetric bounded Encoder/Decoder methods. Invalid owners, enums, style values, duplicates, truncation and trailing bytes reject before Document validation/publication. Unmarked/default documents retain prior versions/bytes; SQLite schema and background worker contract are unchanged.


## Header/image integration

Conditional v31 adds default-header binding/distance, image accessibility metadata and resolved/named aligned-tab policy. Managed image atoms use the existing v28 ownership-ID records with v31-only kind admission. Header role is admitted only by v31 decoders; all historical v1-v30 documents retain their previous version/bytes. Full graph validation rejects orphan owners, invalid text, conflicting tabs and malformed pixel/geometry payloads before publication.


## Memo compatibility increment (qualified Windows profile)

Conditional v32 appends list family/level/marker records, named list bindings and paragraph policies, first-header binding, page-relative frame flags, inline field instruction/cache/property/static-date metadata, custom string properties and bounded semantic math trees. Unique IDs/counts/enums/arity/resource bounds are checked before complete Document validation. Unaffected states keep exact v1-v31 encodings; SQLite schema and background recovery ownership remain unchanged.


## Book compatibility increment (Windows profile qualified)

Conditional v33 appends footer/section ownership, mirrored margins and frame appearance. Versions 1..32 retain their prior byte encodings when no new book properties are present. Decode rejects duplicate/missing owners, invalid enum/range/count values and validates the whole graph before return.


## Structured-report compatibility (implementation in qualification)

Conditional checkpoint v34 appends local control metadata, index definitions and per-section header bindings/distances after the unchanged v33 tail. Indexed identities/counts reject duplicate/missing owners. States without these features retain their historical wire version/bytes.

## Equal-width text columns (SDK 0.37 / writer 0.19)

Conditional checkpoint version 35 appends global/final/per-paragraph section column values after the unchanged v34 tail. Count, owner IDs, section flags and final model validation reject mismatched data. Documents without column metadata retain earlier encoding versions.


## Conditional scientific checkpoint v36

A new MathKind, linked-image URI or authored hyphenation-suppression policy selects
v36 and all preceding feature tails. Old documents retain their previous bytes.
The existing v32 AST encoding stays recursive; only v36 permits appended node
kinds. The v36 tail carries identity-checked image URI, optional named-style policy
and resolved paragraph policy registries. Decoder rejects missing/duplicate owners,
unknown enum/boolean values, invalid trees and trailing data before publication.
Exact recovery and repeated DOCX/raster proofs are owned by science_profile.cpp;
historical format contracts remain part of the regression suite.


## Authored font alternatives (scientific profile)

The v36 tail also retains the owning font-alternative map. Duplicate keys, excessive counts, cycles and invalid family values reject before publication. Earlier checkpoint versions decode an empty map. Declared aliases alone select v36, even when the current machine has the requested font.


## Margin-relative sidebar increment

Conditional v37 carries document automatic-hyphenation policy and identity-checked per-object margin/reflection flags. Ordinary v1..36 documents retain historical encodings; new flags/policy alone select v37 and all preceding feature tails. Duplicate/missing owners, conflicting origin flags and nonboolean values reject before publication.


## Large-document increment (SDK 0.40)

Conditional v38 retains automatic before/after flags and solid paragraph fill in identity-checked style/paragraph tails. Its image section uses backward references to earlier decoded immutable pixel owners, keeping repeated pictures within the unchanged 64 MiB limit. Earlier v1..37 bytes/decoders remain unchanged for documents without new features. Decode builds paragraph/story position maps once so version tails do not rescan all registries per owner. Foreign pixel resources are still isolated at Document admission.

## Conditional v39 floating-table tail
Documents with table placement select v39 and include all older tails plus an identity-checked table set, optional-placement flag and six bounded signed twip values. Earlier documents retain their previous version/bytes. Decode checks owner count/uniqueness, reads the tail before trailing-byte rejection and validates the whole graph. No native widgets, derived page index or transient drag outline is serialized.
