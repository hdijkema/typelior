# Automatic local working-document recovery

Normal startup restores one local working document from
`%LOCALAPPDATA%/Typelior/recovery/document.sqlite`. A new session starts with an
empty paragraph. Native smoke tests bypass that location; test recovery mode takes
an explicit isolated path. This store is **unencrypted SQLite**, separate from
Anathrion/ZC4 data and keys. DOCX files are opened and saved explicitly through the
File menu ([DOCX plan](ROADMAP.md#docx-docx-support-plan)); that workflow is separate from this store,
which keeps the working document. See "DOCX files and recovery" below.

## Data and publication

The owner thread captures `DocumentCheckpoint { snapshot, next_id }` after each
publication. One worker coalesces pending checkpoints, serializes the entire
immutable revision and owns its SQLite connection. It uses WAL, synchronous FULL
and an immediate transaction to insert one complete record. The saved-revision
status advances only after COMMIT. Close explicitly flushes and surfaces failure;
a failed flush keeps the document open.

The schema has application_id `0x5459504c`, user_version 1 and a checkpoints table:
sequence, revision text, payload BLOB, checksum text and UTC creation time.
The transaction compares the expected loaded head sequence before insertion.
Another stale writer fails instead of silently overwriting a newer process.
Secondary windows inside Typelior share the same Document/store and need no
additional writer. The adapter rejects a foreign nonempty SQLite database.

Payload schema v1 uses explicit little-endian values and UTF-8 strings, preserving
canonical text, styles/page values, IDs, stories/tables/frames,
bookmarks and fields. Owned image pixels use the conditional v2 extension below;
selected-character spans use v3, named definitions/links v4 and authored appearance
the bounded v5 extension. All profiles exclude undo stacks, transient selections,
pending typing attributes, fonts and
widgets. Limits are 64 MiB per payload, 8 MiB per string and 100,000 entries per
list. Decode rejects unsupported/truncated/trailing data and validates the full
graph/frontier before publishing a new Document. FNV-1a detects accidental payload
damage; it is not cryptographic authentication or encryption.

Loading scans newest to oldest for a valid full checkpoint. If newer records are
damaged, the host visibly reports fallback to an older valid record. If no valid
record remains, startup fails without replacing the store. In-memory undo is fresh
after reopening. Eight recent checkpoints are retained by default. Cleanup runs
in a separate transaction after a newer checkpoint is durable; failure leaves it
intact. File/Keep latest recovery only requests a retention count of one. This
cleans logical history, not necessarily the file's allocated size or WAL contents.

SQLite's filesystem/storage durability assumptions apply. Copying a running WAL
database requires SQLite backup/checkpoint procedures; no portable backup/export
workflow is provided yet. Disk-full/fault injection, actual hardware power loss,
encryption and schema migrations remain later qualification. Existing ZC4 schemas
and encryption are untouched.

## Verification

- Headless recovery scenario: complete graph byte roundtrip, coalesced latest
  revision, independent read, retained-row bound, stale writer rejection,
  transaction rollback, corrupt-head fallback, restart and foreign/IO failures.
- Actual application subprocess test: start twice with an explicit temporary
  SQLite path and independently inspect revision/UTF-8 payload/integrity.
- Between those runs an independent SQLite writer exits abruptly before COMMIT;
  its partial insertion stays invisible and the next application restores the
  complete saved revision.

Tests use only generated paths. See [source design](../src/recovery.cpp.design.md),
[codec design](../src/checkpoint_codec.cpp.design.md) and
[SQLite decision](../../fltk-writer/docs/adr/032-sqlite-recovery.md).

## Edited tables

The first cell editor reuses v1's existing Table/cell-story/paragraph encoding;
there is no migration or format-version increment. Isolated recovery checks reopen
an edited 2x2 table with multiple cell paragraphs and UTF-8 text, modify it and
publish another CAS checkpoint. The frozen pre-extraction payload still matches
exact bytes. Derived cell geometry, caret, UI and undo stacks are not persisted.

## Image resources and payload v2

Decoded RGBA image resources require additional persisted fields. The SQLite
application ID, table schema/user_version=1, WAL and CAS policy remain unchanged.
Payload v1 still writes exact prior bytes for states without owned image pixels
or character spans;
the reader also accepts payload v2, which appends object-ID/dimensions/RGBA records
after the original registries. The old synthetic checkpoint still roundtrips
byte-for-byte. With no character spans, removing the last resource emits v1 again;
undo restores v2.

This is backward read compatibility, not forward compatibility: old app binaries
cannot read v2 and their recovery logic may select an older v1 checkpoint. Do not
use mixed app versions against a recovery store. No real recovery store is migrated
or read by qualification. Raw RGBA counts toward the existing 64 MiB total payload
limit, including metadata; exceeding it reports a save error. Compression/original
encoded bytes and a larger-resource policy remain future work.

## Selected characters and payload v3

A document with sparse character spans uses payload v3. It retains the v1 graph,
then the v2 image-resource section (possibly empty), followed by nonempty paragraph
records containing owner ID, half-open UTF-8 byte endpoints and resolved font
family/size/bold/italic. Invalid owners, duplicate records, UTF-8 boundaries,
styles, overlaps and noncanonical redundant/adjacent runs reject before publication.
SQLite schema/user_version, WAL, retention and CAS policy do not change.

New readers accept v1/v2/v3. Old readers do not support v3 and may fall back to
older records; do not alternate app versions against one recovery store. Removing
all spans permits v1/v2 again. The frozen 1389-byte pre-extraction v1 fixture stays
exact; recovery tests cover v3 text, mixed defaults/spans and combined owned pixels.
Actual isolated application restart now persists selected-character formatting.
Pending per-window font choices are transient until text is authored, and do not
create a checkpoint or history entry on their own.

## Managed definitions and payload v4

A nonempty document definition registry selects v4. The v1 graph, v2 resources and
v3 span section remain in order (counts may be zero), followed by definitions:
stable ID/key/name, base/next and per-property presence plus values. Paragraph link
records contain owner ID, definition ID and optional explicit page-break override.
Restore validates the full identity/reference/base graph and resolved usage caches.

Without definitions the encoder retains exact v1/v2/v3 behavior. New readers accept
all four; old readers cannot read v4 and may fall back to earlier checkpoints.
SQLite schema/user_version, WAL/CAS/retention remain unchanged. Tests qualify exact
combined pixels/spans/definitions roundtrip, truncation rejection and isolated
application restart with linked Normal plus a direct bold span. Dialog drafts and
pending typing attributes are not authored or persisted until a command commits.

## Appearance extension, payload v5

Underline/strike/text color/highlight/script properties use a v5 profile only when
needed in paragraph defaults, spans or explicit definition patches. A prior v4
prefix is followed by complete paragraph/style appearance records. Decoder checks
unique/known owners, exact counts, enum/RGB bounds and truncation before full graph
validation. Empty v5 style registries are valid. Both unlinked and inherited-style
fixtures roundtrip byte-for-byte; malformed tails reject.

Legacy-only content keeps exact v1-v4 writing and all earlier profiles remain
readable. Older applications reject v5 rather than silently dropping appearance.
SQLite application_id/user_version/checkpoints layout are unchanged. No real user
recovery/patient stores or keys participate in qualification.

## Font effects extension, payload v6

Extended underlines/own color and seven effect flags conditionally select v6.
v5 records append underline_color plus resolved flags for defaults/spans and
optional counterparts for named definitions. Counts, identities, enum bounds and
explicit false are preserved; truncated/invalid data rejects before engine import.
Documents using only earlier properties retain their exact prior v1-v5 encoding.
All six versions remain readable; older applications reject v6 rather than discard
effects. SQLite schema, transactions and retention/concurrency behavior are unchanged.

## Book character typography, payload v7

Scale, signed tracking/manual baseline and kerning policy/threshold conditionally
select v7. Each v6 resolved appearance record appends signed scale/tracking/raise,
unsigned kerning enum and signed threshold. Definition counterparts retain property
presence, including explicit zero/100/font-default, and signed values. Complete
engine import validates all fields before publication. Truncated tails reject.
All v1-v6 readers/exact legacy encodings remain; old applications reject v7.
The isolated SQLite background flush/reopen test retains byte-exact v7 content.
SQLite schema, transactions, CAS and retention remain unchanged.

## Paragraph line spacing, payload v8

A nondefault resolved LineSpacing or any present definition LineSpacing selects v8,
including explicit single. The complete v7 prefix remains in order, followed by
known paragraph IDs/rule/value records and known definition IDs/presence/rule/value.
Counts and duplicate/unknown owners are checked before full engine import validates
rules/amounts. Truncated tails reject. Legacy-only documents retain exact v1-v7
encoding; older applications reject v8. SQLite schema/transactions/retention remain.
Isolated background flush/reopen, explicit defaults and exact legacy bytes are tested.

## Table properties, payload v11

Nondefault TableProperties select v11: complete v10 followed by complete unique
owner records for alignment, indent, UTF-8 title and description. Legacy-only
v1-v10 profiles remain exact. Unknown/duplicate/missing owners, invalid dimensions,
strings and truncated input reject through decode/import. SQLite schema is
unchanged; older applications reject unsupported v11. Selection is view-local and
not stored. Recovery tests use an isolated property document/database and check
roundtrip, reopen and Undo. This is not a DOCX import/export implementation.

## Merged cells, payload v12

Nonempty explicit spans select complete v12 records keyed by table owner ID.
Implicit rectangular tables retain exact prior v1-v11 writing. Record completeness,
unique owners, scalar bounds and canonical coverage validate before accepting an
import. Truncated, zero, overlap/hole or unknown-owner data rejects. SQLite schema
is unchanged and old readers reject v12. Model history and view selections remain
engine responsibilities; SQLite persists authored topology, not widget pointers.

## B.2 table split/join (2026-12-04)

No new schema, payload version or record is necessary. Existing ordered parent
blocks represent upper table, fresh empty separator paragraph and lower table;
table records contain reparented owners/rebased spans. Conditional v12 retains
merged coverage, and unchanged dense documents keep their earlier profile.

The fixture first converts crossing vertical coverage into horizontal spans,
splits at a clean row, flushes/reopens SQLite and checks exact bytes/neighbors.
Join is flushed/reopened again; Undo restores the original lower table ID and gap.
View selections/caret maps remain transient engine history, never a second stored
representation. An older reader still rejects unsupported v12 explicitly.

## Vertical cell alignment, payload v13

A non-top cell selects v13. After the complete v12 scaffold, append the number
of cell stories and `(StoryId, alignment)` for every cell. Values are top=0,
center=1, bottom=2. Require the exact complete set, known unique cell IDs and valid
enums before full graph validation. Non-cell stories cannot carry non-top values.
All-top documents keep earlier byte profiles exactly; SQLite schema is unchanged.
Older readers reject unsupported v13 rather than silently dropping formatting.
Background snapshot persistence and Undo publication use the existing paths.

## Row height metadata, conditional payload v14

A nonempty authored row-height vector selects v14, including complete v13
scaffolding. Append all table IDs, each optional row count, then `(rule,twips)`
for every stored row. Count is zero or exactly the table row count. Require unique
known table IDs, valid rule/value pairs and full graph validation. Canonical
automatic rows retain earlier profiles byte-for-byte; old readers reject v14.
SQLite schema and background immutable-checkpoint publication are unchanged.


## Geometry and appearance, conditional payloads v15/v16

Any parent-relative percentage, RTL grid order or nondefault cell margin selects
v15 after complete v14 scaffolding. Complete unique table records store percentage
and RTL; complete unique cell-story records store top/right/bottom/left margins.
Native sparse border overrides, presets/style flags or cell shading select v16,
including v15. Complete table records store preset, six flags and sparse edge
segments; complete cell records store background/foreground/pattern. Owner sets,
counts, enum/color/dimension bounds and full graph validity are checked. Truncated
records reject. Default-only documents retain their previous byte profiles.

SQLite schema, worker/checkpoint ownership and atomic reopen/history behavior stay
unchanged. Old readers explicitly reject new payload versions. Tests use isolated
geometry/appearance databases and verify exact encoding, reopen and Undo.


## Cell text direction, conditional payload v17

A non-horizontal cell direction selects v17 and complete v16 scaffolding. Append
all cell stories as `(StoryId, direction)` records, where horizontal=0, clockwise=1
and counterclockwise=2. Require the exact complete set, known unique cell IDs and
valid enums before full graph import. Non-cell stories cannot carry direction.
The 64 MiB encoder bound is checked after the final extension. Old default profiles
retain exact bytes; old readers reject v17. SQLite schema/worker ownership remains.
Tests cover isolated reopen/Undo, truncation, invalid enum, duplicate IDs and count
mismatch; previous v1-v16 compatibility remains in the same suite.

## Repeated table headers (2026-12-05)

Row properties now offers Header rows (zero disables repetition), also reachable
from the table ribbon/context size controls. It edits a private Table draft,
validates merged-boundary compatibility, preflights canonical layout and commits
one expected-revision edit. Cancel/error leaves source/history unchanged.
The engine owns prefix membership and pagination; writer owns caret occurrence;
Typelior owns controls, translations and conditional v18 persistence. See engine
TABLE-HEADERS.md and writer ADR-078. No new reusable widget or dependency is added.
The icon is original MIT SVG and shares existing theme/DPI/disabled treatment.

Full row splitting, floating tables and broad physical-input/DPI qualification
remain open. Text-to-table conversion is not yet implemented.

### Conditional payload v18

Any nonzero header prefix selects v18 and complete v17 scaffolding, followed by
the full table set as `(ObjectId, header_rows)` records. Decode requires the exact
count, known unique table IDs, bounded row counts and a fully validated graph;
merged owners crossing the header boundary reject. The final 64 MiB bound includes
the extension. Defaults retain older exact encoding; older readers reject v18.
Isolated SQLite reopen/Undo, truncation, invalid counts and unknown IDs are tested.

## Keep a fitting table together (SDK 0.17)

`TableProperties::keep_together` defaults to false. The existing validated
`Edit::set_table_properties` authors the option in one history step; equal values
are no-ops. Splits inherit it, join requires matching properties. Canonical layout
measures all intact bands. If their total fits one page body but not the remaining
space, move the whole table to the next page. If it is taller than the body,
ordinary band pagination and repeated headers remain active. Keep-with-next
paragraph lookahead reserves the whole table only when that complete group is
feasible; oversized groups fall back to the existing minimum-fragment policy.

Nested tables remain inside their parent intact band. This does not implement
splitting an oversized row or floating placement. Typelior's Table page owns the
private checkbox/preflight, writer owns no new state. Conditional v19 appends the
complete unique table-ID/boolean set to complete v18; false defaults retain exact
older encodings and the SQLite schema is unchanged. Rebuild static SDK clients.
Host tests exercise fitting/oversized tables, repeated headers, chained
introductions, history/split/join, private drafts and isolated recovery.

## Conditional v21: cell options and table-default margins

A complete v20 prefix is followed by all keyed table-default margins and all keyed
cell option triples (wrap, fit, inherit margins). Cardinality, duplicate IDs,
ownership, flags and bounded margins are validated before publication. Unknown
versions remain rejected. Legacy default padding infers inheritance; custom
padding infers explicit ownership. A new explicit-default versus inherited-latent
custom distinction requires v21. Other documents keep their previous exact bytes.
The SQLite schema/publication/checksum/history path is unchanged.

## DOCX files and recovery (2026-12-07)

Opening a DOCX publishes the imported graph as one ordinary revision, so the
background worker checkpoints it exactly like typing. The checkpoint codec needs no
new payload version and the SQLite schema is unchanged; the imported graph encodes as
the profiles its content requires (tables, spans, styles, appearance) and is tested
through `encode_checkpoint`/`decode_checkpoint` with its advanced ID frontier.

- The replaced working document stays available through Undo in the session and in
  the retained recent checkpoints. That is not a backup: later checkpoints retire it
  (eight by default). Save it with *Save as DOCX* before opening another file if it matters.
- Saving exports the current immutable snapshot to a file. It does not touch the
  recovery store and does not mark anything "clean" for recovery purposes.
- The association between the working document and a DOCX path is held in memory
  only. After a restart the recovered document is not linked to the file, so *Save*
  stays inactive until *Open DOCX* or *Save as DOCX* sets the path again.
- A large package can expand beyond the 64 MiB checkpoint payload limit. The import
  and the document remain valid, but the recovery status then reports the encoder
  error instead of "Recovered locally"; saving a DOCX is the way to keep the content.

## Heading outline payload v22 (2026-12-07)

Conditional v22 extends complete v21 with all paragraph ID/outline records and
all named-style ID/presence/optional-outline records. Heading values 0..8 and body
9 are validated; style absence inherits, explicit 9 overrides a heading base.
Count mismatches, missing/duplicate/unknown IDs, invalid flags/levels and trailing
bytes reject. Earlier documents retain exact v1-v21 bytes; older payloads decode
with body/absent defaults. SQLite schema/user_version and worker CAS are unchanged.
Engine 0.21/writer 0.2 must be rebuilt together. Named-style/history, recovery
re-encoding and malformed outline tests are part of the model DOCX workflow.

Approved partial DOCX Open clears the source save association, just like Undo/Redo
of a whole-document replacement. Ordinary Save stays disabled until explicit
Save As. No original DOCX path is persisted by the recovery codec.

SDK 0.22 mixed selection introduces no payload version: selection scopes are
view-local transient anchors. Ordered paragraph insertion and table replacement
use existing document primitives/history, so recovered content remains encoded
by the existing conditional profiles. The v22 outline payload remains unchanged.

## Conditional contextual spacing payload v23

v23 is selected only when a resolved paragraph enables contextual spacing or a definition explicitly authors true/false. All prior blocks precede complete paragraph-ID booleans and style-ID presence/value records. Unknown/duplicate/missing IDs, invalid flags, truncation and trailing bytes reject before validated publication. Earlier bytes decode false/absent and documents without the property keep their exact prior byte profile. SQLite schema and recovery worker policy are unchanged. Older binaries reject v23; engine 0.23/writer 0.5 require rebuilt consumers.

## Conditional hyperlinks payload v24

Documents containing semantic links select v24: all prior extension blocks, then complete paragraph-ID link arrays with first/last byte offsets and target/tooltip strings. Decoder checks complete unique IDs, range/text bounds and canonical UTF-8 metadata before publication. No-link documents retain prior bytes and SQLite schema is unchanged. Older binaries reject v24; engine 0.24/writer 0.6 require rebuilt consumers.


## Conditional numbering payload v25

Documents with ListDefinitions select v25. After all v24 blocks, complete definition
records contain ID/kind/start/pattern, followed by complete unique paragraph-ID/list
bindings. Counts, enum/start limits, patterns, global ID uniqueness and references
are validated before publication. Truncated/trailing data rejects. Earlier payloads
remain readable and list-free states retain their exact prior bytes. SQLite schema,
background-worker ownership and CAS policy do not change; older readers reject v25.

## Conditional ligature payload v26

Resolved nondefault ligature policies or an explicitly authored style optional
select v26. All preceding blocks remain, followed by complete paragraph-ID/default/
span policy records and complete style-ID/presence/value records. The span count
must match the canonical character spans. Duplicate/missing IDs, invalid values,
truncation and trailing bytes reject before publication. Old versions decode to
font_default/absent. Unauthored documents retain their previous bytes; SQLite,
worker ownership and CAS policy do not change. Older readers reject v26.

## Conditional endnote-role profile v27

Endnote objects or stories select v27 and all prior extension blocks. The layout
of those blocks is unchanged; v27 permits appended StoryKind 4 and AnchoredKind 3
in the existing structural records. Versions 1..26 keep their old enum bounds.
A downgraded payload containing endnote roles rejects, as do missing owners,
mismatched note kinds, cycles, truncation and trailing bytes. Ordinary/footnote-only
states keep their earlier exact profile. SQLite and background recovery are unchanged.
There is no new file-import or render admission implied by decoding these values.

## Conditional managed-reference profile v28

An inline_reference flag selects v28 plus all preceding extension blocks. The last
block contains only a count and unique note object IDs. Decoder bounds the count,
rejects missing/duplicate/non-note identities and sets their flags before full
canonical validation of the slot bytes, exclusive anchor, role and ownership.
Truncation/trailing bytes and downgraded payloads reject. A literal U+FFFC without
a flag is plain text and cannot recreate a note. Unmanaged notes and ordinary
states keep their v1-v27 profiles. SQLite and the recovery worker/CAS policy are
unchanged; older applications reject v28.

## Conditional note policy v29

Nondefault DocumentState.notes selects v29 and all earlier extension blocks. The last
eight numbers store foot/end format/start/restart followed by both placement enums.
Decode bounds enum/start values and validates the complete graph before publication.
Default policy retains previous versions/bytes, including unmodified recovered
reference formatting. SQLite schema and background worker/CAS policy are unchanged;
older binaries reject v29.

## Endnote geometry does not extend the format (2026-12-10)

SDK 0.30 adds derived endnote glyph/story flow and source editor contexts only.
Source atoms, ownership and effective policy already live in conditional v27-v29;
no new authored field, SQLite schema or checkpoint byte profile is added. Generated
numbers, note prefixes and separators are rebuilt from the restored snapshot.
