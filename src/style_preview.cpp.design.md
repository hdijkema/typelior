# Same-engine draft preview

Data owns PageRenderer, RGB storage and the FLTK image borrowing those pixels.
update resolves font resources through FontCatalog and creates an A4-width
synthetic page. It applies the supplied style to the central sample and invokes
canonical layout_document: real font bytes, axes, authored size, alignment,
indentation, spacing, wrapping and glyph placements are shared with the editor/PDF.

The page containing the sample is fitted into the borrowed box at its screen
scale. The shared renderer draws gray context; a filtered copy of the canonical
line list draws the selected paragraph black. Pixel composition changes palette,
not shaping or line positions. Replacing an image detaches the old borrowed pointer
before freeing its backing store. Clearing the label to null avoids FLTK reserving
an empty text line beside the image; the flat white box clears old preview ink.
The box image is detached on destruction.

This is a fitted synthetic illustration, not a crop of the live document. Very
large geometry may show only the sample's first page; pagination, neighboring live
content and arbitrary rich objects are not demonstrated by the small sample.
Diagnostic non-paged builds show an explicit unavailable-preview message.
Actual light/dark main/Font captures and the production font/PDF tests qualify the
Windows path. No Helvetica/Times approximation is used for these dialog previews.

## Compact Font group and appearance

Dim context is rendered without the selected paragraph before full-color focus
compositing. Otherwise min-compositing gray and explicit colored glyphs would darken
selected ink. Context overrides authored paint; focus keeps actual color/highlight.

Font-only preview uses a synthetic page matching the preview's width at 96 dpi,
normal paragraph geometry and centered alignment. It draws up to natural point size
and centers vertically, shrinking only to fit the sample height. Contextual paragraph
previews keep their authored indents/alignment/page-width policy. This is presentation
over a private synthetic document; selected definitions and canonical layout are not
modified. Exact face/appearance, device scale and shared RGB renderer remain in use.

## Style-pane and raster qualification (2026-12-02)

For a nonempty style-name sample, Data retains one private FontBinding loaded via FontCatalog::load. The row width supplies the synthetic page, margins are 90 twips and authored alignment is retained; hidden is disabled only for the illustrative name. Images remain clipped/borrowed and are detached before replacement. Font/context callers retain the existing default path.

## Table interaction and window placement (2026-12-02)

Data now optionally borrows a target widget. Both modes share the same synthetic layout/raster path. A table passes exact logical bounds/DPI and draws the borrowed image through TableCellImageDrawer; direct widget callers delegate with their native bounds. Destruction detaches only an existing borrowed widget. No native widget is allocated for a resource-only preview.

## Preserve native preview frames

The widget-bound overload subtracts FLTK's native box border dimensions before
rasterizing. The centered image therefore leaves the surrounding native frame
visible. Cell/resource previews retain their explicit-size path and no extra inset.
This changes illustrative preview dimensions only, not canonical document layout.

## Single-line ribbon samples

fit_width on a non-context, nonempty name uses a wide synthetic page to avoid
breaking words. Canonical line left/width bounds determine a uniform width fit;
the existing height fit still applies, with 1/15 logical pixel per twip as the
maximum. The raster origin centers the measured text in the tile. Actual fonts,
colors/effects and physical device density remain canonical. Other callers keep
the established wrapping/context path. The native gallery regression checks one
ink band for Heading 1 in an 80px image; explicit captures qualify the resulting
name rather than accepting a mid-word wrap.

Long/large names may therefore display at a smaller apparent point size. The
precise authored size remains available in the Font controls; a narrow tile is
an illustrative style choice, not a calibrated size comparison.


## SDK 0.41 storage

Private style-validation/preview candidates explicitly detach the relevant shared registry or page-line vector before erase_if. The canonical source and other immutable snapshots remain unchanged.
