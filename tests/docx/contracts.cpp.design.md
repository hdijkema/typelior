# contracts.cpp

## Responsibility

Executable behind the DOCX qualification tests. It builds synthetic documents through the public editing API, exports and re-imports them, and exposes `inspect` and `compare` operations for Python tests and optional Word captures.

## Structure and internal flow

`fixture` creates styles, Unicode text, tabs, soft breaks, character effects, bookmarks and optionally merged, nested and bordered tables. `roundtrip` exports twice (deterministic bytes), imports the result and compares source story order, effective character/paragraph properties, owner spans, table/row/cell properties and visible borders independent of IDs. It also checks bookmarks, used styles, source immutability, rejection of an unsupported field, opt-in omission reporting and cancellation. `inspect INPUT [OUTPUT] [lossy]` imports a file, prints the coverage report and may export; `compare` imports two files and compares semantics. `open_into_live_document` imports the exported fixture with `first_id` at a live document's frontier, replaces the document in one edit and checks reading-order equality, Undo/Redo with the restored selection, that standalone identities and `first_id` 1 are rejected.

## API, ownership and failure behavior

Exit codes: 0 success, 1 invalid/failed operation, 3 unsupported feature with a printed report. Files are written only to explicit output paths; this is test equipment, not Typelior's save workflow.

## Relationships and qualification

Links `turjan::docx` from an installed SDK or an explicit engine source checkout. Driven by packages.py, corpora.py, mutations.py and verify-word.py. Passing roundtrips cover the declared strict profile only, not arbitrary Word fidelity.

## Semantic hyperlink comparison (2026-12-09)

The independent canonical compare now includes complete hyperlink ranges, targets and tooltips in each paragraph. Equality is independent of relationship IDs and XML segmentation; existing character/layout/bookmark/table checks remain.


## Single-level lists (2026-12-09)

Semantic comparison checks membership, definition kind/start/pattern and source-order derived label values, independently of reallocated IDs. This catches accidental restart/continuation changes across paragraphs and nested tables.
