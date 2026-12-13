# Explicit-path document phase measurements

This headless harness reads one immutable DOCX and writes only a fresh caller-selected directory. It separately times import, recovery encode/decode, host font binding, uncached layout, model transaction, asynchronous session publication and export. Repeated isolated text edits exercise worker paragraph reuse; complete retained page/line/glyph/caret geometry is compared with the public uncached paginator. Undo restores every source paragraph and font-resource replacement is checked independently. Timings are local observations, not OS keystroke-to-pixel, GUI responsiveness, p95 targets or cross-platform guarantees. Exceptions fail the process; no normal preferences, clipboard, Word instance or recovery store is accessed.

The ordinary typing target excludes paragraphs with object-replacement atoms, so the latency samples cannot accidentally measure only an image-only paragraph. The independent native document-input probe retains its object-adjacent burst and whole-document selection/replacement/Undo coverage.


## Shared cold-reference comparison

Complete source/glyph/caret/page/cell/row/border comparisons use layout_compare.h,
also consumed by owned native input probes. Work counters and cache identity are
excluded; the independent public paginator supplies the expected geometry.
