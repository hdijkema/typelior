# Native counterparts for Word option probes

Eight in-memory engine fixtures mirror generate-cell-options.py's font request,
page, fixed table/grid width, padding, source LF and cell options. Write PDFs and
a compact line/width CSV only to the explicit owned output directory. Word itself
is never started by this target. Source construction bypasses DOCX on purpose:
matching behavior here does not establish a production DOCX importer or roundtrip.
The offline comparison records policy matches and known differences separately.
