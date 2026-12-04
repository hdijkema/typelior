# generate-table-spans.py

Generate a synthetic Word oracle input using the existing deterministic DOCX ZIP/
paragraph generator. Author a 3x3 fixed-width table with a top-left 2x2 merged
region, explicit gridSpan/vMerge and cell margins/borders. Nine labels appear once
in canonical owner order. Source ZIP metadata, package XML and SHA256 are stable.
This is test-fixture generation, not a document-engine DOCX import/export API.
Only the explicit test-owned destination is written; no user documents/macros run.
