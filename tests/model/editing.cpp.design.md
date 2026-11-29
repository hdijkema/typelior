# Headless editor/recovery boundary scenarios

Exercise grouped typing/undo/redo, UTF-8 combining deletion, CRLF/plain paste,
paragraph versus soft breaks, whole-body replacement and exact canonical history.
Invalid UTF-8/grapheme commands must leave the snapshot unchanged. Composition
replacement uses byte counts and rejects intervening view edits. Restore validates
and preserves allocator frontier with a fresh transient history.

Uses public writer core only, synthetic memory state and no GUI/files/user data.
This is a workflow test in Typelior, not a second engine implementation. Actual
native event and clipboard adapters have separate viewport scenarios.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
