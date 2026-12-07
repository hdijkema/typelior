# document_selection.cpp: native mixed selection regression

A generated paged document includes a table between body paragraphs. The original
widget fails select_all with 'Text edit cannot cross a table'. After correction,
the existing widget command and actual Ctrl+A from a cell must include every
paragraph/cell, then replacement/Undo must remove/restore the table atomically.

The fixture adds another table separated by ordinary paragraphs, dispatches actual
FL_PUSH/FL_DRAG/FL_RELEASE through the canvas and requires mixed scope/text and
visible canonical selection geometry. NativeEvents supplies a complete shortcut
payload. The window/fonts are test-owned; no user documents, recovery or native
clipboard is used. Installed-consumer and native repaint suites complement the
focused failing/passing case. Platform IME/physical-device campaigns stay open.

The native pixel assertion captures only the test-owned window and checks the
selection palette. Window startup/paint must settle before capture; this is
separate from canonical geometry and must not be bypassed by weakening the
selection-color threshold. Readonly selection cannot mutate source.
