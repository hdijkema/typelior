# Office dark chrome

Dark neutral UI surfaces and light label/field text with visible selection/borders.
Presentation applies this through reused fltk-css and separately sets page-workspace
darkness. White paper and authored text remain unchanged. No CSS rule changes the
Document's style, font binding or page setup. Native smoke exercises toggling both
variants without replacing the canonical layout result.
The universal selection-color accent is #4774a8. The writer uses its ordinary
FLTK selection property and contrasting glyphs, independently of paper/PDF colors.
The native scrollbar selector uses track #292c31, thumb/arrow buttons #626975 and
arrow glyphs #e4e6ea. This overrides the universal selection accent for scrollbars
while retaining native FLTK interaction/painting. Document paper remains white.

## Native ribbon chrome

tabs and group inherit chrome background/text, including ribbon pages and captioned
groups. Native tab selection uses a neutral pane shade, keeping small tab labels
readable; document text selection keeps its separate universal accent. Buttons and
scrollbars remain native themed controls. The application calls ribbon.layout after
theme changes; no authored geometry, font or payload changes. Actual full-window
light/dark and narrow overflow captures were inspected.

## Ribbon button states

The ribbon class uses a flat chrome-colored normal background, bounded hover,
checked and active borders/backgrounds. CSS :active is the supported pressed state;
:checked reflects native toggle value. Separate bold/italic classes retain button
letter styling through CSS redraw. SvgButton recolors artwork in the host and
refreshes composed images against the current state background. Native fields,
menus and gallery buttons retain ordinary controls. Actual light/dark captures
qualify contrast; UI CSS still never reaches document shaping or PDF.

## Flat native baseline

The host opts into flat standard FLTK boxes; this paired CSS supplies the palette.
Chrome/checked shades are quieter; wrapped buttons use four-pixel CSS radii.
Native inner fields/menus keep solid scheme boxes rather than arbitrary CSS radii/
states. Authored color/highlight belongs to the engine, not UI theme CSS.

The properties class uses 13px text consistently with the light theme. Native
browsers use the dark field surface. fltk-css maps inactive tab pages to their
resolved background, retaining the shared blue accent for actual list selection.
