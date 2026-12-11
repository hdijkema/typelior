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

This tests native widget behavior at the selected zoom; it is not OS input injection,
IME/clipboard qualification, full DPI stress, application packaging or a p95 benchmark.


## Structured-report compatibility (implementation in qualification)

Generic explicit-path qualification also exercises visible header stories and skips absent secondary kinds. Pointer setup starts from another source selection, synchronously scrolls retained geometry into the canvas and checks the exact source offset, preventing off-screen/stale-selection false positives.


Click within the first visible glyph/atom advance and the visible vertical clip, using synchronous scroll/dispatch. This proves an actual different source selection instead of passing because a frame was already selected. Stage/identity/offset diagnostics contain no private prose.
