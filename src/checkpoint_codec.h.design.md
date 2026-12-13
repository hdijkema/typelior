# Host checkpoint encoding contract

The application codec accepts a coherent valid DocumentCheckpoint (immutable state
plus allocator frontier), not a live Document. It returns an owned versioned byte
sequence. Decode rejects unsupported versions, oversized/truncated/trailing input,
invalid enums/UTF-8/styles/topology and an unsafe ID frontier before returning a
validated checkpoint. The format is for Typelior recovery, not DOCX or ZC4.

Current model fields are preserved explicitly, including stories, tables, frames,
bookmarks and fields. Basic table layout is available; frames/fields/image layout
remain unsupported. Transient
selections, in-memory undo stacks, font bytes and widget state are excluded. The
checksum is unkeyed FNV-1a for corruption detection, not authentication/encryption.
See RECOVERY.md for schema, publication and limits.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Image resource version boundary

The writer emits the exact existing v1 layout when no object owns pixels, including
legacy metadata-only images. Documents with image pixels use payload v2: unchanged
base registries followed by object-ID/dimensions/binary-RGBA records. The reader
accepts both and validates full independent ownership through Document import.
SQLite application ID, schema version and transaction/CAS behavior are unchanged.
Payload v2 is not readable by old v1-only app binaries; do not mix app versions
against a recovery store, whose old reader may fall back to an older checkpoint.

## Character payload v3

Unstyled/image-free snapshots still emit exact v1; image-only snapshots emit v2.
Any direct character spans require v3, which retains the image-resource section
(including zero count) and appends canonical per-paragraph span records. Readers
accept all three and validate through Document import. SQLite schema is unchanged,
but old binaries cannot read v3; this is backward reading, not forward compatibility.
Pending view-local typing attributes are not persisted until text is inserted.

## Managed styles, SDK 0.3

The codec now reads v1/v2/v3/v4. Named definition states use v4; plain, image and direct-character states retain their previous writer versions. Old binaries are not forward compatible with v4.

## Compact Font group and appearance

Appearance is encoded in bounded v5 extensions; all v1-v4 input stays readable.
Legacy-only content retains its former version/bytes. Older applications reject v5
rather than silently losing properties. The SQLite schema/container is unchanged.

## Preferred columns (v10)

Conditional v10 retains physical table column widths through exact bounded codec
records and canonical import validation; automatic-only states keep prior byte
profiles. SQLite schema is unaffected and older readers reject v10 explicitly.
See the implementation design and [table chapter](../docs/ROADMAP.md#tables-table-editing-plan) for scope.

## Outline compatibility

The existing encode/decode API additionally supports conditional payload v22 for
heading/body outline semantics. The wire extension is described in the codec
implementation design and RECOVERY.md. Default documents keep older exact bytes;
SQLite schema is unchanged. Engine 0.21/writer 0.2 require rebuilt consumers.

## Conditional contextual spacing

The unchanged encode/decode API additionally supports conditional v23. False/absent defaults retain old payload meaning; explicit false definitions are preserved. See the implementation design and RECOVERY.md. No SQLite migration occurs.

## Semantic hyperlinks

Conditional v24 appends complete per-paragraph UTF-8 link ranges, target and tooltip
values. Earlier payloads remain readable and link-free states keep their previous
exact bytes. Invalid/truncated/duplicate records reject before publishing a
DocumentCheckpoint; the SQLite container is unchanged.


## Single-level lists (2026-12-09)

The existing API supports conditional v25 semantic numbering without a SQLite migration. Earlier payloads decode with empty definitions and ordinary paragraph membership; older readers explicitly reject v25.


## Explicit ligature policy (2026-12-09)

The unchanged codec API supports conditional v26 ligatures. Earlier v1-v25 inputs remain readable; older binaries reject v26 rather than dropping shaping choices. This is a document payload change, not a SQLite migration.


## Endnote structural enum gate v27

Endnote ownership selects a complete v26-shaped payload with version 27; only then
are appended StoryKind 4 and AnchoredKind 3 admitted. Earlier enum bounds and
ordinary/footnote-only bytes remain unchanged. The public codec signatures and
SQLite schema do not change; decoded topology is validated before publication.

## Managed inline reference ownership v28

The public signatures are unchanged. A final unique managed-note ID set enables
source-slot ownership; literal U+FFFC alone carries none. Canonical decode validates
exclusive anchors/slots and note topology before publication. Prior profiles and
SQLite remain unchanged. See the implementation design and recovery contract.

## Note policy/appearance increment (2026-12-09)

The unchanged encode/decode signatures now support conditional checkpoint v29 for
nondefault NoteSettings. Decoder still validates before returning an owned
DocumentCheckpoint. Defaults retain former bytes; older readers reject v29. See
checkpoint_codec.cpp.design.md for the eight-value tail and failure contract.

## Floating table recovery
The conditional v39 tail preserves real floating table placement and source order. The public byte/checkpoint ownership API and 64 MiB bound remain unchanged; old applications reject this newer version rather than dropping placement.
