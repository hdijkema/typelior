# Native nested oversized-row editing qualification

Own one synthetic document/session and two real FLTK paged views in one test
window. Reuse NativeEvents to exclude ambient desktop input from this process;
paint/focus/size continue through native FLTK. Explicit injected canvas events
click a continued child source occurrence selected from actual geometry, never
assuming which numbered page starts that child.

Six source insert/Undo cycles preserve canonical bytes and visual occurrence and
refresh the second view. Child column drags at 75/100/150 percent author no
intermediate edits and commit one undoable change without changing the parent.
The point is chosen inside the visible fragment, including when its midpoint
would lie below the viewport. A repeated child header edits one canonical source,
updates all copies and restores with Undo. Readonly rejects. Deferred caret-reveal
timers are observed for 45ms after refresh, not ignored by immediate assertions.

Arguments supply the pinned font and owned screenshot directory. The process
restores synthetic FLTK fields/dispatcher and closes its window. It does not touch
user windows, documents, preferences or native clipboard. One window/two views
with injected events is not physical multi-window/DPI/stress qualification.
