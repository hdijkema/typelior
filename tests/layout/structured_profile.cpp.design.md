# structured_profile.cpp design

Headless integrated model/layout/recovery test over structured.py's independent
fixture. Uses actual system/bundled FontCatalog resources. Three physical pages
retain the cover header for the page where the first continuous section began;
subsequent pages use the body header and new vertical margin. Conditional table
font/fill/banding and a direct fill override remain canonical appearance.

The index remains a multi-paragraph field with editable source paragraphs. PAGEREF
uses final layout rather than the deliberately incorrect cache. Inserting a hard
break before its target changes the displayed page, preserves caches and supports
Undo. Conditional v34 checkpoint encoding must roundtrip exactly. Three strict
DOCX generations preserve index ownership and complete retained line geometry.
Outputs stay under the explicit supplied build directory; originals/preferences/
native input/clipboard never participate.


Additional checks cover a wrapping date atom with no virtual offsets, valid/invalid local dropdown/calendar changes, whole-body replacement of inline fields/indexes with one Undo, zero-hanging number/tab separation, adjacent page constraints and legacy header reservation alongside a section tail.
