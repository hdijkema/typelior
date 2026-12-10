# Native independent note-story input

Two test-owned FLTK windows share one installed LayoutSession and document, while
retaining independent tracked selections. Process-local NativeEvents excludes
real desktop input and restores synthetic mouse/key globals. No OS clipboard,
external app or user document is accessed.

Retained note-prefix source positions drive actual canvas clicks. Down/Home/End/
Ctrl+A must stay in the current note; typing/Undo leaves main text unchanged.
Cross-story drag is ignored and Shift-click begins a new local range. A host-supplied
context callback receives the real note position. Removing/Undoing the reference
collapses/restores the other view's live selection. Every wait is bounded and both
windows are hidden before exit. Full application insertion/return controls and
actual DOCX note parts remain separate gates.

An optional third argument selects footnotes using the identical fixture and input
assertions. CTest invokes the two modes serially. Both consume real retained note
geometry; synthetic input is process-local and never controls the user's windows.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Before real note input, both modes resolve parent/reference targets and select them through the current view. Subsequent hit/navigation/typing/history/context checks retain the same synthetic windows and bounded waits; no user app/clipboard is involved.


## Note interchange qualification (2026-12-10)

Both native fixtures now first roundtrip through real DOCX parts, resolve fresh note identities from retained synthetic content and then exercise navigation/input/history on the imported graph. Subsequent source ownership deletion/Undo still affects the other view correctly.
