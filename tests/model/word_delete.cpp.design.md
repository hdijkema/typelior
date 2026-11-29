# Atomic word deletion qualification

This headless installed-core scenario owns synthetic in-memory Document/TextEditor
instances only. reset seeds text and clears transient history, caret positions
selection, and checks inspect public authored state/selection/history results.
No GUI, fonts, user files, clipboard or Word process is involved.

The test distinguishes word motion (which can skip blank paragraphs) from deletion:
within a paragraph it consumes one token/space span and stops at the paragraph edge;
at that edge it joins exactly one adjacent paragraph. Table/document barriers cause
no revision/history. Exact selection deletion takes precedence over word extension.

Cases cover UTF-8/combining text, curly apostrophe, TAB/NBSP, ZWJ emoji, punctuation,
soft LF, empty paragraphs, indentation, restored paragraph identities/styles/carets,
reversed multi-paragraph selections, another view and a surviving bookmark. Undo
and redo must restore original state, with separate history entries per command.
A no-op must still break typing grouping; invalid direction must reject unchanged.
Exceptions fail CTest directly, independent of debug assertions.
