# Automatic local working-document recovery

Normal startup restores one local working document from
`%LOCALAPPDATA%/Typelior/recovery/document.sqlite`. A new session starts with an
empty paragraph. Native smoke tests bypass that location; test recovery mode takes
an explicit isolated path. This store is **unencrypted SQLite**, separate from
Anathrion/ZC4 data and keys. DOCX/open/save-as workflows belong to step 4.2.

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
all current canonical text, styles/page values, IDs, stories/tables/frames,
bookmarks and fields. It excludes undo stacks, transient selections, fonts and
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
