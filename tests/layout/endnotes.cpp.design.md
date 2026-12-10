# Installed endnote geometry and rendering regression

The standalone installed SDK consumer constructs synthetic body/cell references,
upper-Roman counters and long independent endnote paragraphs. Shared layout must
wrap and paginate those stories while preserving immutable source bytes, exact
story/paragraph IDs and atomic U+FFFC source caret/cluster sides. Each actual note
page has default separator geometry; prefixes occur once per owned note.

The source editor changes a note body independently and Undo restores source
allocations/pagination. Empty notes have one editable offset after their generated
prefix. Mixed footnotes now admit the SDK 0.31 profile; page-dependent numbering remains a negative layout control;
actual DOCX note export stays strictly unsupported. Outputs are owned test PDF and
Cairo page PPMs for independent Poppler verification, using the supplied pinned
font. No native window, user document or clipboard is accessed.

Additional probes cover repeated table headers (one note body), nested/rotated
references, intrinsic widths, combining neighbors, whole-word marker wrapping and
unsupported hidden references/note tables. A feasible four-line kept note moves
together without an orphan separator remaining on the body page.

A double-spacing regression requires precisely twice the natural note line height,
so generated prefix measurement cannot multiply paragraph leading a second time.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Managed note export is now positive: strict DOCX reopen retains the long mixed-table endnote pagination. Existing legacy/hidden/counter/note-table layout limits remain separate controls.
