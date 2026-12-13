# Pinned first external corpus

Own only source metadata and independently observed OOXML property expectations;
no DOCX/PDF binaries are committed. Three LibreOffice files at the recorded
immutable revision cover four table-margin definitions, pct width 3000 and
text-relative floating placement/non-overlap. One shared upstream notice has its
own byte identity. Each case records name, URL, size, SHA256 and XPath checks.
The stage remains fixture qualification. engine_docx_io describes the existing
diagnostic contracts, explicitly not a Word compatibility pass; the obsolete
not-implemented status is removed. Byte identities and XPath checks are unchanged.

Read by explicit fetch.py and offline qualify.py/CMake test registration. Changing
bytes/expectations requires upstream/source/provenance review, not blind baseline
regeneration. Local cache admission is not a blanket right to redistribute files.
