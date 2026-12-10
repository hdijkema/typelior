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


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Actual managed note DOCX is now a positive control. A colored/tracked/explicit-ligature marker survives strict export/reopen and v30 recovery with exact bytes; equal edits are no-ops, Undo restores the default and truncated payloads reject. Existing v1/v29 controls remain unchanged.

Marker-only font names also pass the existing canonical UTF-8/NUL/CR validator. Invalid names reject both atomic marker edits and untrusted recovered structure; the published snapshot stays unchanged.
