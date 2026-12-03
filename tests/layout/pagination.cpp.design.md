# pagination.cpp design

## Paragraph pagination (2026-12-03)

Pinned-font fixtures use exact 100-twip line boxes in a six-line page body. Assert legacy behavior, widow/orphan boundaries, keep-lines/chains, oversized/tiny-page progress, explicit breaks, paragraph-to-table joins and caret/selection geometry. Production PageRenderer writes widow/chain PDFs to the explicit output directory; this is our contract, not Word equivalence.

## Word reference scale

The same fixture checkpoints also emit seven production-engine PDFs at exact
15pt lines, 15pt margins and 450x120pt pages. This makes the six-line body
ordinary enough for Word while preserving the original boundary scenarios.
Reference snapshots are separate from synthetic small-line tests and do not
mutate their authored inputs.
