# endnotes.cpp

This synthetic model/recovery probe owns an in-memory Document and separate body,
footnote and endnote content, including an endnote anchored in a table cell. It
uses public Edit commands and the production checkpoint codec; no
private document, GUI, clipboard, URI or user recovery store is accessed.

It checks matching note roles, reference movement during body insertion, note
text editing without body edits, object/table ownership-closure deletion, exact
live-range/identity Undo and complete recovery bytes. Downgraded v26 and truncated
payloads reject. Mismatched roles, cyclic attachment and floating-note placement
reject without publication. Ordinary checkpoints remain v1. The strict export
negative control ensures model availability does not silently admit unmapped notes.

The source editor now admits an owned note text range, while a range between body
and note text still rejects. Atomic Edit primitives and tracked ownership/history
retain their existing checks. Geometry/PDF/native behavior is qualified separately
in the installed endnote layout and viewport probes, not inferred from this model
test. Actual DOCX note-part export remains a strict negative control.
