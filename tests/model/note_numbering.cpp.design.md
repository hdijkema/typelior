# Note numbering, reference appearance and settings regression

The synthetic in-memory probe exercises source order versus allocation order,
independent foot/end counters, nested cells, Roman starts, policy no-op/Undo and
renumbering after deletion. Derived labels never alter source text. Reference
formatting resolves through ordinary spans; new references are superscript while
caret/replacement typing beside them stays normal unless explicitly overridden.

Revision-bound complete/partial page contexts qualify restart behavior and reject
stale/duplicate/unknown occurrences and invalid policy. Recovery v29 retains exact
nondefault settings; note-free defaults stay on earlier bytes. Strict DOCX settings
roundtrip is separate from the negative control that actual notes still reject.
No native windows, external clipboard, private documents, note layout or Word
visual claim is involved.

The mixed Ctrl+A regression replaces a leading note plus a table with ordinary
text and checks normal script, complete ownership cleanup and table removal. It
failed before the common insertion-style path was applied to structural selection.
