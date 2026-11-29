# Canonical editable table scenarios

This core-only scenario inserts a synthetic 2x2 body table through TextEditor,
checks split text/caret placement and exact insertion undo/redo, then edits cell
paragraphs through the same text commands as body paragraphs. Cell select-all and
replacement stay within a story; nested insertion and cross-cell selection reject.

Tab order/exits use stable row-major cell stories without layout. Removing a table
maps cell carets to surviving body text; undo restores text/identities/other-view
selection. A recovered checkpoint remains independently editable with no shared
mutable graph. Invalid dimensions/context publish no changes. No fonts, files,
GUI, real recovery store or native clipboard are involved.

Late-created cell selections also undo table insertion to its parent boundary,
then redo with stable identities. This covers inverse append maps for carets with
no original pre-insertion registration, separately from exact original-caret undo.
