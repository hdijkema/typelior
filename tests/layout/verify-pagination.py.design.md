# verify-pagination.py design

## Paragraph pagination (2026-12-03)

Read production PDFs with pypdf independently of engine line structures. Check exact page/Line counts, physical page boxes and embedded Unicode font resources. Synthetic files only; no Word, GUI or user document is opened.

The chain artifact includes one Line heading plus three Line body lines on its
second page, in addition to the distinct Heading two text. Expected counts
therefore include the heading, guarding against losing its glyphs in PDF output.
