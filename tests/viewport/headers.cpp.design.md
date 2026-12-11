# headers.cpp design

Serial two-window native FLTK fixture using one document/LayoutSession. Imported header source and image atom receive test-local physical pointer hits at multiple zooms, vertical/Home/End/Select All keys, image replacement/deletion, split/Undo and editing from the second view. It checks shared revision publication and strict DOCX reopening while main text is unchanged. The event dispatcher filters real user input; windows and font are test-owned.


## Memo integration qualification

Additional first-header frame tests use only process-local mouse/key events and owned windows: physical hit at 80/100/125 percent, local Ctrl+A, replacement, shared second-view update, Undo and strict DOCX reopen. No native clipboard, preferences or OS input injection is used.


## Book compatibility increment (Windows profile qualified)

Adds footer physical pointer hits at 80/100/125 percent, local Ctrl+A/replacement, two shared views, Undo and strict save/reopen. Only fixture-owned windows and process-local events are involved.

Footer fixture installation reimports its standard DOCX at the current document
ID frontier before replace_document; live identities are never recycled.

Each footer zoom case starts with a different body selection, scrolls the retained
footer point into the canvas and asserts its visible bounds before clicking. This
prevents an off-screen synthetic event or a previous footer selection from passing
as a successful physical hit. The exact source byte offset is checked as well.
Scrolling, coordinate measurement and dispatch are synchronous: event-loop polling
between them could run the old body's deferred caret-reveal timer and invalidate
the measured point. No production timer or input behavior is changed.
