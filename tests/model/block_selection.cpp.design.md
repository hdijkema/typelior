# block_selection.cpp: mixed structural selection contracts

The fixture authors two independent tables separated by a paragraph and bounded
by outside text. Direct TextEditor APIs select forward/reverse partial body
ranges and cross-table endpoints. Tests check exact source-order text projection,
selected paragraph scope, boundary-preserving character formatting/case and atomic
replacement. Undo must restore owner IDs and another editor's original caret.

A table-only range checks insertion at the selected boundary instead of appending.
Ctrl+A/Delete clears the complete body, including cell topology; malformed UTF-8
must preserve both selection and immutable source. All state is generated in memory;
no user files, GUI, recovery or OS clipboard is used. It links only turjan::core.
