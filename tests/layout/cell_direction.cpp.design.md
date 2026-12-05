# Cell direction verification

Synthetic canonical layout with three text axes. Verify inverse caret/hit, transformed selection/ink, horizontal nested isolation and exact-row clipping. Explicit pinned font and artifact directory; no user documents.


Intrinsic auto-fit must use the physical rotated width. Centered alignment must
not increase natural row height; blank inline space must hit the correct text
column. These regression cases are separate from PDF artifact generation.
