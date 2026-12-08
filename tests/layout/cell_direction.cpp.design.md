# Cell direction verification

Synthetic canonical layout with three text axes. Verify inverse caret/hit, transformed selection/ink, horizontal nested isolation and exact-row clipping. Explicit pinned font and artifact directory; no user documents.


Intrinsic auto-fit must use the physical rotated width. Centered alignment must
not increase natural row height; blank inline space must hit the correct text
column. These regression cases are separate from PDF artifact generation.

## Long nested rotated text

A generated auto-height child inside an intact outer row contains a long passage.
The regression requires multiple rotated columns, complete contiguous source-byte
coverage, one page, no overflow issue, unchanged source and inverse hits to the
same paragraph. Its separate PDF makes the native wrapping visible. It reproduces
the old unbounded-intrinsic-height failure without private document content.

The three-label axis/ink fixture now authors a 1600-twip minimum row explicitly.
Its intended contract is unwrapped quarter-turn projection and searchability,
not an assumption that automatic rotated rows always retain a tall unwrapped
shape. The compact auto-row Word control is qualified separately. Existing
inverse-hit, caret, selection, nested, exact-row and long-wrap assertions remain.
