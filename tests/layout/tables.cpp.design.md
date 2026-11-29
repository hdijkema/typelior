# Canonical basic table layout/output scenarios

A synthetic 12x2 table on a small authored page exercises equal-width columns,
cell paragraph line breaking and whole-row pagination. Public geometry must retain
all cells, keep row pairs together and include measured text in their cell height.
Hit tests inside either column/padding must resolve to that cell story. Cell text
selection works while cross-cell ranges reject; undo restores exact cell geometry.

PageRenderer writes a PDF and explicit per-page RGB PPMs plus a physical cell
manifest for an independent Poppler/Python check. Paths/font are command inputs;
no OS fonts or GUI participate. An oversized row rejects explicitly rather than
silently dropping text. This qualifies the initial equal-column, unsplit-row profile,
not nested/merged tables, authored column widths, repeated headers or Word parity.
