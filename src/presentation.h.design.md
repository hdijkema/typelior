# Application presentation and translation ownership

Presentation owns one stylesheet, a built-in en/nl selection and an optional injected
translation callback. tr returns owned strings: callback override first, then the
selected built-in catalog, then unchanged English IDs. language accepts only en/nl,
clears a prior callback on success and preserves both on validation failure. Removing
a callback restores the selected built-in language. All operations are GUI-thread only.

Application copies results into windows, controls, tooltips and menus. A language
change never rewrites authored text, canonical styles, font resources or geometry.
Unknown messages remain readable English; full gettext/plural tooling is not bundled.
See [translation behavior](../docs/TRANSLATION.md) and [plan](../docs/ROADMAP.md#formatting-formatting-dialogs-delivery-plan).

apply parses shared embedded Office/dark CSS, applies shared native palette and ordinary
widgets, and redraws chrome. The borrowed stylesheet outlives CSS-aware native
controls because Application declares Presentation before its windows. Parsing failure
reports the concrete first diagnostic before palette/widget changes. Document
PageRenderer never consults this stylesheet. Property window text size is scoped by
a CSS class; native selection, layout and editing behavior remain in FLTK/components.

style_caption(key,name) translates only an unchanged built-in preset key/name pair.
Custom or renamed style names remain authored text even if they equal another UI ID.
The preset map is host policy; smoke checks all six against preset_definition.

## Shared menu correction (2026-12-04)

The public apply contract now selects the embedded fltk-css Office/dark base
including reusable ribbon/property roles, with no host overlay. Ownership,
GUI-thread limits and document independence are unchanged.
