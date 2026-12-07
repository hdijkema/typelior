# Native input adapter contracts

Deliver FLTK key payloads to actual paged canvases in two windows, restoring the
process-local event globals after each call. Exercise UTF-8/AltGr-like input,
grouped undo/redo across windows, Backspace, Enter/Shift+Enter, copy/cut/paste,
read-only mode and FLTK composition replacement bytes. Wait with a deadline for
shared current layout after edits.
Ctrl+Right, Ctrl+Shift+Right and Ctrl+Left are delivered through the actual FLTK
canvas before a newly edited layout has been adopted; expected UTF-8 word stops,
selected text and unchanged authored snapshot are checked independently.

Ctrl+Backspace/Delete is tested with the DEL-byte payload Windows may supply,
including FLTK composition reset, word deletion and cross-window undo/redo with
original caret restoration. Read-only keys must be consumed without mutation.
Selected text deletes exactly; a paragraph-edge command removes only one separator,
and undo restores the original paragraph count/caret. All commands use the same
pending-layout-compatible path as actual key dispatch.

Use clipboard 0, which the inspected Windows FLTK driver keeps in-process; tests
never replace the user's system clipboard. These tests qualify the event adapter,
not real Windows IME candidate UI/dead-key OS delivery, system clipboard formats
or other platforms. Those remain explicit manual/platform qualification tasks.

## Native cell commands

The synthetic native scenario inserts a 2x2 table through the public view command,
types across Tab/Shift+Tab navigation, uses Enter and Ctrl+A inside one cell and
copies/pastes text through process-local clipboard 0 into another cell/view.
Physical Down must stay in the same column. Remove/undo restores the cell caret.
No native system clipboard, user document or normal app recovery is accessed.

## Native row/column commands

Public view row/column insertion changes canonical dimensions. Undo from the other
window restores the original cell caret. Both wrappers reject a read-only view
without publishing a revision. Synthetic data and process-local clipboard policy
remain unchanged; no physical system clipboard qualification is claimed.

## Native nested ownership

The actual view inserts a nested table and inner text. Removing the inner table
and undoing from the other view must restore the inner caret/text and two owners.
No keyboard/clipboard buffer flattening or second widget model is used.

## View-local typing attributes

A pending 20 pt font leaves document and the other window's state unchanged. A
real native key inserts text with canonical size spans, and native Ctrl+Z restores
prior spans while clearing obsolete pending attributes. The sole regular font
binding suffices because the fixture changes size, not family/face. All input is
synthetic and clipboard tests remain confined to FLTK clipboard 0.

## Book character typography (2026-12-02)

The existing two-window native input sequence now gives only the first caret scale/tracking/raise/kerning/threshold, types through the real key adapter and verifies stored character values. The other window retains local input state; undo restores exact preceding spans. Clipboard testing remains process-local.

The cell clipboard portion explicitly invokes the editor's scoped select_all.
Native Ctrl+A now means the complete main document and is qualified by the new
document_selection native fixture. The remaining cell copy/paste/Tab assertions
keep their original narrower purpose.
