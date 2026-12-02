# Office light chrome

Simple neutral native UI palette, white fields/buttons, restrained borders and a
Segoe UI/sans-serif UI font request. fltk-css applies it to application chrome and
native palette. Authored white paper and Liberation document typography are drawn
separately and remain unchanged. This is basic preview presentation, not a full
ribbon theme or accessibility/release qualification. Dark CSS is its paired variant.
The universal selection-color accent is #0066cc; the paged writer consumes its
standard widget property and selects contrasting glyphs. Ordinary input fields
retain their separate pale accent. Paper/PDF colors are unaffected.
The native scrollbar selector supplies separate neutral track (#eeeeee), thumb/
arrow-button (#b5bac1) and arrow (#4e535b) colors. Its more specific selection-color
overrides the universal text-selection accent. Native FLTK scrolling/painting is
reused without a custom scrollbar widget or changes to document layout.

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

Property windows opt into the properties class. Its descendants use 13px text;
ordinary ribbon/document sizes retain their own policy. Native browsers have white
field backgrounds and keep the normal selection accent. Fl_Tabs page chrome is
adapted by fltk-css because native inactive tabs use the page selection_color.
