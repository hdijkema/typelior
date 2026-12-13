# Word observation metadata recorder

`record(inventory, capture, mapping)` consumes a complete existing owned Word
capture plus explicit alias-to-upstream-filename JSON. It never launches Word.
Input SHA256 must match the pinned inventory; captured saved-DOCX/PDF bytes must
match the capture receipt. Duplicate/unsafe aliases and incomplete/no-PDF/no-save
captures reject. The CLI writes explicit output metadata for review.

The output retains Word version/build/time, source/output hashes, page/paragraph
counts and exact logical-text digest via campaign.body_text; it excludes prose
and personal environment details. COM paragraph counts are kept separately because
table row/end virtual entries differ from real OOXML paragraphs. No full semantic,
layout or macro equivalence is asserted. `word-observations.json` was reproduced
from the local ignored four-file capture; its design describes evidence boundaries.
The explicit output may not replace inventory, alias mapping or any capture
evidence; reviewable metadata is written separately.
