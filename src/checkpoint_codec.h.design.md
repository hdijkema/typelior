# Host checkpoint encoding contract

The application codec accepts a coherent valid DocumentCheckpoint (immutable state
plus allocator frontier), not a live Document. It returns an owned versioned byte
sequence. Decode rejects unsupported versions, oversized/truncated/trailing input,
invalid enums/UTF-8/styles/topology and an unsafe ID frontier before returning a
validated checkpoint. The format is for Typelior recovery, not DOCX or ZC4.

Current model fields are preserved explicitly, including stories, tables, frames,
bookmarks and fields even though their layout is still unsupported. Transient
selections, in-memory undo stacks, font bytes and widget state are excluded. The
checksum is unkeyed FNV-1a for corruption detection, not authentication/encryption.
See RECOVERY.md for schema, publication and limits.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
