# document_input.cpp design

A generic explicit-read-only-path native probe, separate from application startup
and user preferences. CTest supplies the independent synthetic book; a private
acceptance file can use the identical path without source-name logic or any write
to the input. FontCatalog supplies actual immutable system/bundled resources.

Two owned FLTK windows share one document/session. Process-local complete pointer
and text-event payloads exercise eight rapid keystrokes while layout is pending,
local history grouping, whole-document Ctrl+A/replacement/Undo, visible footer and
text-frame Select All/replacement/Undo, shared publication and strict in-memory save.
The preceding dispatcher/global event payload is restored by scope; system input,
clipboard, preferences and user recovery stores are untouched. A bounded settle
loop requires the exact published revision before geometry is read.

Optional --all-stories checks every rendered nonempty secondary story, including
each footnote/endnote, instead of the default first header/footer/textbox per kind.
This bounds the established large-book probe while qualifying every sidebar and
note in smaller documents. Every edit is undone before the next story is targeted.

This tests native widget behavior at the selected zoom; it is not OS input injection,
IME/clipboard qualification, full DPI stress, application packaging or a p95 benchmark.


## Structured-report compatibility (implementation in qualification)

Generic explicit-path qualification also exercises visible header stories and skips absent secondary kinds. Pointer setup starts from another source selection, synchronously scrolls retained geometry into the canvas and checks the exact source offset, preventing off-screen/stale-selection false positives.


Click within the first visible glyph/atom advance and the visible vertical clip, using synchronous scroll/dispatch. This proves an actual different source selection instead of passing because a frame was already selected. Stage/identity/offset diagnostics contain no private prose.

## Equal-width text columns (SDK 0.37 / writer 0.19)

The same explicit-path probe qualifies second-column pointer input and Up/Down crossing the column boundary, then burst typing, shared history and whole-document replacement/Undo. Only owned event payloads/windows are used.

Column pointer probes select the requested retained column even when a paragraph spans both columns. A typed character is checked at the exact right-column source offset in the shared second view, followed by Undo and keyboard boundary navigation.

## Single-paragraph and exact main-story selection

The explicit-path probe now checks actual Ctrl+A boundaries. For a paragraph-only
body, the selection must start at the first paragraph byte zero and end at the
last paragraph's authored byte length. For a mixed body it must cover the complete
main-story block range. The old selected-text-is-longer-than-one-paragraph premise
incorrectly failed valid one-paragraph documents. This strengthens multi-paragraph
and structural scope while allowing a real single paragraph; product selection
behavior is unchanged. The local whitespace DOCX and existing book/report/science/
margin/column native fixtures exercise these paths with the same two-view input,
replacement, Undo and save/reopen checks.
