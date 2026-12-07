# Canonical editable table scenarios

This core-only scenario inserts a synthetic 2x2 body table through TextEditor,
checks split text/caret placement and exact insertion undo/redo, then edits cell
paragraphs through the same text commands as body paragraphs. Cell select-all and
replacement stay within a story. Individual LiveRange registrations still reject
cross-cell endpoints; mixed editor ranges use separate collapsed anchors and are
qualified by block_selection.cpp. Nested insertion is qualified separately below.

Tab order/exits use stable row-major cell stories without layout. Removing a table
maps cell carets to surviving body text; undo restores text/identities/other-view
selection. A recovered checkpoint remains independently editable with no shared
mutable graph. Invalid dimensions/context publish no changes. No fonts, files,
GUI, real recovery store or native clipboard are involved.

Late-created cell selections also undo table insertion to its parent boundary,
then redo with stable identities. This covers inverse append maps for carets with
no original pre-insertion registration, separately from exact original-caret undo.

## Row/column growth

An independent labeled 2x2 table grows to 3x2 then 3x3. Assertions retain original
row-major IDs/text, corresponding new-cell caret and original caret after undo.
A late registered caret in an inserted row undoes to its corresponding neighbor.
An imported checkpoint independently retains expanded membership/new-cell text.
Invalid index rejects without state publication; a 64-column table rejects more.
The original insert/remove/cell boundary scenarios remain separate.

## Nested authoring/history

An outer cell paragraph splits around a 1x2 inner table. Undo restores the exact
parent byte caret; redo retains inner IDs. Inner typing and row insertion stay in
the inner owner. First/last-cell Tab exits target the parent prefix/suffix, and
inner delete/undo preserves the outer table. Sixteen levels are accepted by the
headless editor; a seventeenth rejects without publishing state.

The cross-cell guard now calls Document::track directly: that invariant is still
required even though TextEditor can represent mixed structural scope without a
cross-story registration. The following cell replacement fixture keeps its original
scoped editor selection and assertions.
