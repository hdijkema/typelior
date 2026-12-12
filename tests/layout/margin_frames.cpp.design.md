# Complete margin-frame editing and flow proof

qualify imports one explicit read-only DOCX, resolves immutable fonts in the host
and verifies body source-byte conservation, nonoverlap with both sidebars and no
silently clipped visible frame ink. It measures raw ink after removing line clips;
trailing empty paragraphs may extend outside a fixed box without hiding ink.
Each frame must share its anchor page and use the
physical page-margin origin; earlier body text on that page must exercise wrapping.

A separate synthetic continuation starts a long paragraph on the preceding page
and verifies that its nonzero source-offset continuation wraps beside the sidebar.
This prevents late displacement after a paragraph was already shaped at full width.
Another multi-page synthetic paragraph anchors a nonwrapping box at its final
byte; the physical box must follow that final source line rather than the first.

The fixture checks theme appearance/reflection, exact v37 recovery, three standard
DOCX generations, retained geometry and every page's raster identity. Independent
story edits, Undo/Redo, strict edited export/recovery and sidebar movement use real
engine commands. A PDF stays in the supplied test folder for visual inspection.
CTest uses synthetic input; the same harness may explicitly read ignored private
input without modifying it. Native pointer/keyboard behavior is a separate serial
document_input test; the harness never touches user preferences or the OS clipboard.
