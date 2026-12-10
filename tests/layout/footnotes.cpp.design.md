# Installed footnote flow regression

This headless installed-SDK consumer creates synthetic owned footnotes through Edit,
measures them with a supplied pinned font and validates real story/caret boundaries,
unique source lines, reference-before-note order and no footer/body/table overlap.
It covers long carried paragraphs, short page-bottom/beneath-text placement, mixed
endnotes, immutable snapshots, note/source editing and exact Undo, repeated table
headers, impossible reference bands and unresolved page counters.

A feasible keep-with-next heading must move with its footnoted successor. Two
co-located references with a multipage first note must admit the second note later
without reordering it. Geometry rejection is required for unsupported combinations.
The primary long fixture writes an isolated PDF and retained full-page Cairo PPMs
for verify-endnotes.py --footnotes. No user file, Word, window or clipboard is used.
This proves the bounded component profile, not DOCX note-part support or a live Word
comparison. Explicit note breaks, custom separators and reference-bearing row
continuation remain separate gates.
