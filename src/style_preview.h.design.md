# Private canonical style-preview resources

StylePreview owns rendering resources around a borrowed parent-owned Fl_Box.
The box must outlive the adapter; destruction detaches its image before owned
pixels/image are freed. This is application composition of an existing widget,
not a new FLTK widget API.

update accepts resolved paragraph values, loads their actual font and renders an
isolated synthetic document. It never mutates the user's document/history. Errors
propagate so callers can retain the draft and show a useful error. All calls are
on the GUI thread. context adds dim preceding/following paragraphs; the font child
uses one sample. See [implementation](style_preview.cpp.design.md).

## Style-pane and raster qualification (2026-12-02)

The borrowed target is any Fl_Widget, including a flat GalleryItem row. update accepts an optional style-name sample. Empty sample retains the Font/context preview; nonempty sample loads a private exact font without advancing document resource generation.

## Table interaction and window placement (2026-12-02)

Resource-only construction supports table previews without dummy widgets. The explicit update overload requires positive logical width/height and finite positive density. image() borrows the retained raster until update/destruction. Existing widget-backed callers keep their original API; calling implicit-dimension update in resource-only mode throws.

## Fitted gallery names

The explicit-dimension update overload optionally accepts fit_width=true for a
non-context style-name sample. This lays out one line and uniformly shrinks its
measured bounds into the tile, never enlarging beyond natural point size. It does
not change authored formatting. Existing dialog/table callers default to their
previous wrapping. Image ownership and density contracts are unchanged.
