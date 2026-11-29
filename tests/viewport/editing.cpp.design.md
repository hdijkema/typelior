# Native input adapter contracts

Deliver FLTK key payloads to actual paged canvases in two windows, restoring the
process-local event globals after each call. Exercise UTF-8/AltGr-like input,
grouped undo/redo across windows, Backspace, Enter/Shift+Enter, copy/cut/paste,
read-only mode and FLTK composition replacement bytes. Wait with a deadline for
shared current layout after edits.
Ctrl+Right, Ctrl+Shift+Right and Ctrl+Left are delivered through the actual FLTK
canvas before a newly edited layout has been adopted; expected UTF-8 word stops,
selected text and unchanged authored snapshot are checked independently.

Use clipboard 0, which the inspected Windows FLTK driver keeps in-process; tests
never replace the user's system clipboard. These tests qualify the event adapter,
not real Windows IME candidate UI/dead-key OS delivery, system clipboard formats
or other platforms. Those remain explicit manual/platform qualification tasks.
