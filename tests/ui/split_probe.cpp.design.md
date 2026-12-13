# Actual host cell-split qualification

The test-build-only Application::split_probe opens one explicit read-only DOCX
in the real host using a fresh caller-selected recovery directory. The smoke
constructor suppresses user preferences. It selects a cell at the first/middle/last
eligible table, scrolls that cell into the owned view and invokes the normal split
command. A scoped process-local FLTK timeout finds this process's modal controls,
sets two columns and calls the real OK callback. No OS mouse/keyboard input,
clipboard, Word session or existing recovery store is accessed.

CSV records time from that callback to current layout and paint flush, including
preflight, command/history, worker publication and host chrome. The 20-ms automated
modal response delay and initial import/font/layout are excluded. Each accepted
command must add one cell; complete independent cold geometry and exact original
paragraph/table-owner Undo follow outside timing. Caller data survives until the
modal callback returns, and the timeout is explicitly removed before leaving its
scope. GUI failure closes only this fixture's window and returns nonzero.

This is a three-position local observation, not a percentile, physical-input or
compositor guarantee. It requires a display and runs serially after compilers and
other native tests have finished. Private files are never registered in CTest.
