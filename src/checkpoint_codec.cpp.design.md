# Explicit bounded checkpoint schema v1/v2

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

encode_checkpoint counts resource-bearing objects. With none it emits byte-identical
v1; otherwise it writes version 2 and appends a resource count after fields. Each
record contains owner object ID, width, height and length-prefixed binary RGBA8.
Encoder::blob checks the remaining total 64 MiB budget before appending; the string
limit is separate. Raw pixels are not UTF-8 strings or native C++ structures.

Decoder accepts versions 1 and 2. Its dimension method validates before narrowing;
blob bounds a borrowed input span before ImageData copies it. Missing/duplicate/
non-image owners reject. ImageData checks multiplication, dimensions and exact byte
length; Document import independently owns and validates the whole recovered graph.
Truncation, unknown versions and trailing bytes reject. Image-free states continue
using v1 even after a previously illustrated document removes its final resource.

Raw decoded pixels deliberately avoid a core decoder dependency; compressed source
preservation, color profiles, large-image limits and storage compression are later
decisions. The existing 64 MiB total checkpoint cap still applies, including metadata;
several images or one maximum-size resource can exceed it and saving reports an error.
