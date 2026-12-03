# verify-pagination.py design

## Paragraph Word references (2026-12-03)

Live mode validates complete capture, DOCX text/page-break properties, actual Word controls/font/line spacing, PDF hashes/page dimensions and per-page text against engine PDFs. --report-only retains differences without claiming a passing gate. --offline regenerates source hashes and compares current engine page boundaries against the reviewed baseline without COM or Word. Optional PDF-test Python needs pypdf; normal app execution does not. This checks paragraph page boundaries, not exact glyph geometry or general DOCX interoperability.
