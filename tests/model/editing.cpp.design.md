# Headless editor/recovery boundary scenarios

Exercise grouped typing/undo/redo, UTF-8 combining deletion, CRLF/plain paste,
paragraph versus soft breaks, whole-body replacement and exact canonical history.
Invalid UTF-8/grapheme commands must leave the snapshot unchanged. Composition
replacement uses byte counts and rejects intervening view edits. Restore validates
and preserves allocator frontier with a fresh transient history.

Uses public writer core only, synthetic memory state and no GUI/files/user data.
This is a workflow test in Typelior, not a second engine implementation. Actual
native event and clipboard adapters have separate viewport scenarios.
