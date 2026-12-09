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

This test proves the canonical prerequisite only. There are deliberately no note
number/layout/PDF/native editing-context or DOCX preservation claims yet.

TextEditor intentionally still rejects note stories; its native/headless note
selection command surface is outside this ownership-only increment.

The TextEditor boundary is an explicit negative control; edits use an atomic
Edit::erase/insert transaction. Both an ordinary document and a legacy footnote
remain v1, and the latter roundtrips to exactly the same bytes.
