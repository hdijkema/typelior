# Phase 2 results and phase 3 entry gate

Verified on Windows x64, MSVC 19.44 Release, 2026-11-28. Phase 2's scoped model
foundation, library qualification and early architecture experiments are complete.
This does not mean a complete rich-text editor or Word-compatible engine exists.
The [writer roadmap](../../fltk-writer/roadmap.md) separates subsequent work.

| Deliverable | Actual result | Remaining boundary |
| --- | --- | --- |
| Positions/history | UTF-8 byte positions, grapheme boundaries, live affinity ranges and exact undo/redo | Caret/IME and visual navigation follow layout |
| Style/page inputs | Resolved paragraph formatting with provenance; physical twips | Mixed runs and cascading styles remain unimplemented |
| Bookmarks/fields | Revisioned IDs/anchors; REF plus explicit-context PAGEREF/PAGE/NUMPAGES | Rich inline fields and actual pagination pending |
| Unicode profile | utf8proc 2.12.0/data 18 aligned with HB 15.2; upstream 9/9 | Bidi/itemization/line breaking require their own qualification |
| Shaping/font reuse | Pinned HarfBuzz 15.2 and FreeType 2.15, independent static builds; headless probe 1/1 | Production adapter and fallback pending |
| Rendering/PDF reuse | Cairo 1.18.6 static build with documented small patch; producer/verifier 2/2 | Explicit pages only; no paginator or tagged PDF |
| Structure research | Table cells, anchor, note, linked frames, review range; probe 1/1 | Topology must enter canonical state before UI use |
| Word reference | Six source-hash-bound inputs; Word 16.0.20625 saved six DOCX and exported seven PDF pages; independent checks pass | Word self-roundtrip only; our importer/layout is not implemented |
| Recovery | Host-owned revision-consistent serialization/publication contract | Storage adapter/crash recovery not implemented |

## Executed verification

- Writer component 3/3, headless core 1/1, reinstalled core/view consumers 1/1 each.
- Typelior source and installed consumption 4/4 each, including the optional
  **offline** Word metadata check; standalone headless semantic scenarios 1/1.
- Separate typography 1/1, structure 1/1 and positioned rendering/PDF 2/2.
- Optional Word capture completed using pywin32 312. The bounded runner completed
  all six; a disposable-process safety check rejects stale/non-Word identities.
  No user documents, existing Word sessions, patient files or keys were used.
- Actual Word-resaved XML retains authored scalar text, tabs and soft breaks. PDF
  page counts/dimensions were verified and all seven content previews inspected.
  Own PDF pages/direct bitmap were also visually inspected.

The checked-in Word JSON baseline permits ordinary regression checks without Word.
Generated PDFs/images remain under build. They are reference evidence, not approved
writer layout goldens. Word's Unicode case used additional Mincho/Segoe/Aptos faces;
requested family alone does not establish comparable typography. See the
[reference protocol](../tests/reference/README.md).

## What phase 3 must do first

Integrate ordered story/block topology into the single canonical DocumentState and
undo/history authority ([ADR-027](../../fltk-writer/docs/adr/027-canonical-stories-and-blocks.md)).
The structural experiment deliberately demonstrates why a writable Typelior sidecar
breaks undo. Do not connect that research graph directly to the application UI.

Then introduce the renderer-neutral shaped-run adapter with pinned font ownership,
line flow, initial pagination and layout-driven native painting/hit testing. Basic
DOCX import/export, true text editing, recovery, Scheme, AI providers and production
review remain later work. Performance targets, non-Windows builds, an entirely
open-source compiler toolchain and clean-machine distribution are unqualified.

Subsequent work is now underway: [phase 3.1 progress](PHASE3-PROGRESS.md) records
the implemented canonical topology and optional directed-run shaping adapter.
The phase 2 results above retain their original scope and verification counts.
