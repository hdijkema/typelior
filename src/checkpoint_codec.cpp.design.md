# Explicit bounded checkpoint schema v1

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
