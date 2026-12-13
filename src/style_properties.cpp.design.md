# Font property editor and page routing

style_draft_values resolves a caller-owned private definition inside a copied
snapshot, using a temporary identity only for illustrative preview/validation.
edit_style_properties routes Font locally and Paragraph/Tabs to the independent
paragraph_properties implementation. No real Document or persistence owner enters
these nested property editors.

The Font editor owns native family/face/size lists, underline menus/colors,
tri-state effects and the Advanced page for tracking/scale/raise/kerning. read
builds a private character patch; update resolves it and renders canonical previews.
Only validated OK copies the character group; Reset and Cancel preserve their
inherit/keep semantics. Marker formatting remains outside the Font tab.

Reusable font/color/number widgets remain in independent libraries. Concrete
property_dialog helpers provide parent-owned native controls and modal callbacks,
whose function-object lifetimes cover nested loops. Font menu SVG images and
StylePreview resources remain owned until the modal has closed.

See [paragraph module](paragraph_properties.cpp.design.md),
[private modal helpers](property_dialog.h.design.md), [preview](style_preview.cpp.design.md)
and [current architecture](../docs/ARCHITECTURE.md). Actual native smoke probes live
under tests/ui/application_smoke.cpp; headless/layout/recovery tests qualify the
engine fields separately. Word/OpenType/locale/accessibility parity remains open.

## Compact localized composition

Font uses a 540 by 510 logical-pixel window with closer family/face/size columns,
three effect columns, common preview positioning and the shared native dialog scale.
Font/Advanced tabs remain standard Fl_Tabs. Dutch text uses the same tr boundary;
font family names and stored character values are never localized. Unsupported
OpenType controls/default-template actions remain in the explicit formatting plan.


## Explicit ligature policy (2026-12-09)

Font/Advanced adds the native Ligatures choice under OpenType features. Index zero is Inherit/Keep existing; sixteen explicit modes include none. The old legacy shaper default displays as unauthored. Read/update/reset preserve optional semantics; the advanced preview uses office/affinity/fi/fl/st through canonical rendering. The form remains compact; color/font controls retain their existing shared components.


## SDK 0.41 storage

Private style-validation/preview candidates explicitly detach the relevant shared registry or page-line vector before erase_if. The canonical source and other immutable snapshots remain unchanged.
