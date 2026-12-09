# Canonical ligature contracts

Synthetic named styles test inherited standard/contextual policy and explicit none,
including a base-definition edit and Undo. Direct spans exercise mixed selection,
caret/insertion state and typed text retaining its exact style. All sixteen masks
survive strict DOCX export/reimport; conditional v26 re-encoding is byte-stable.
Truncated payloads and an invalid enum reject before publication. No fonts, GUI,
private documents, Word process or native clipboard are required.

An empty paragraph with legacy font_default above an explicit base must report
ligature-font-default on strict export; Undo restores the previous styled text.
