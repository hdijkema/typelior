# Headless editor/recovery boundary scenarios

Exercise grouped typing/undo/redo, UTF-8 combining deletion, CRLF/plain paste,
paragraph versus soft breaks, whole-body replacement and exact canonical history.
Invalid UTF-8/grapheme commands must leave the snapshot unchanged. Composition
replacement uses byte counts and rejects intervening view edits. Restore validates
and preserves allocator frontier with a fresh transient history.

Uses public writer core only, synthetic memory state and no GUI/files/user data.
This is a workflow test in Typelior, not a second engine implementation. Actual
native event and clipboard adapters have separate viewport scenarios.

The word-navigation scenarios use public TextEditor commands and synthetic UTF-8:
accents/combining marks, internal apostrophe, punctuation, TAB/NBSP, selection across
paragraph boundaries and empty paragraphs, ZWJ emoji and a table barrier. Invalid
direction rejects, while motion preserves the immutable snapshot and another view's
caret. Tests assert user-observable positions/selected text rather than reproducing
the Unicode categorization implementation. No fonts/layout/GUI are needed.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
