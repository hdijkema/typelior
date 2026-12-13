# Word acceptance receipts and logical-text reference

Four pinned public inputs were opened read-only by the existing bounded owned
Word harness, macros disabled, then saved as DOCX and exported to PDF. Version,
build, time and input/output hashes bind the observations; raw prose and captured
artifacts stay in ignored build storage. `record_word.py` reproduces this file.

Logical body paragraphs come from Word-resaved XML, including table paragraphs
but excluding textbox stories. COM enumeration counts are recorded separately:
one table includes a virtual end-of-row paragraph with no source XML counterpart.
The exact UTF-8 JSON-array digest preserves meaningful whitespace/breaks. These
receipts establish Word acceptance and a narrow text oracle, not full document
semantics, pagination, fidelity or editing/macro equivalence. Pipeline success
plus digest match leaves full Word parity unqualified. Stale input identities
are rejected by campaign.references and its synthetic contract.
