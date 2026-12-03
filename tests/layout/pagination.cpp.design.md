# pagination.cpp design

## Paragraph pagination (2026-12-03)

Pinned-font fixtures use exact 100-twip line boxes in a six-line page body. Assert legacy behavior, widow/orphan boundaries, keep-lines/chains, oversized/tiny-page progress, explicit breaks, paragraph-to-table joins and caret/selection geometry. Production PageRenderer writes widow/chain PDFs to the explicit output directory; this is our contract, not Word equivalence.
