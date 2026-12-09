# Installed note-reference API / layout admission boundary

This standalone layout-suite consumer links only the installed turjan::layout/core
package, using public Document/Edit/TextEditor and editing_boundaries. It reads the
already pinned test font, never user documents or a system font catalog.

A normal body first lays out successfully. Adding a managed reference must remain
valid canonical data while layout explicitly rejects unsupported note flow. Moving
across/deleting the atom through the installed editor restores exactly the original
body and ordinary line widths. Undo/Redo, including a late note-content live range,
must preserve identities and source sides. The same font bindings provide positive
layout controls around the negative note-layout check.

This qualifies installed headers, aggregate/library matching and conservative
admission. It does not render a note, create native windows or claim Word/PDF note
compatibility. The richer ownership/recovery scenarios live in tests/model.

SDK 0.29 also qualifies installed notes.h: derived lower-Roman defaults, authored
superscript and an upper-Roman start override (IX). The layout negative gate is
unchanged; successful label projection does not admit physical note rendering.
