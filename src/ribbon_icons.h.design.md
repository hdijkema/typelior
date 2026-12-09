# Host SVG theme adapter

Includes the private generated ribbon-icon-data.h, whose constants contain the
pinned local MIT Fluent System Icons subset. Replaces the former three original
application geometries with coherent command assets; provenance, exact
hashes, upstream license and notice live in resources/icons.

themed copies a markup string and changes #212121 foreground only, to #303b4b for
light chrome or #e5e9ef for dark chrome. The source asset/constant is immutable.
Application records button/markup/size bindings and reapplies themed copies on a
theme switch. Existing fltk-toolbar::SvgButton retains image ownership, DPI-aware
rendering and disabled/selected background refresh; Fl_Css_Widget supplies native
hover/checked/active appearance. No icon policy is added to the generic ribbon.
Normal builds are offline. Light/dark/narrow/panel captures check actual rendering.

## Compact Font group and appearance

The pinned Fluent subset now includes font controls. themed retains UI foreground
substitution; accented adds a host-owned last-color swatch to a runtime copy.
Automatic/no-highlight keeps an outline. Pinned MIT source bytes/hashes stay unchanged;
icon colors are host UI state, never document formatting authority.

## Word reference refinement (2026-12-04)

Original table artwork adds foreground (#212121), insertion/structure blue (#1473b4), deletion red (#c4314b) and property-sheet paper (#fafafa) tokens. themed changes runtime copies for dark chrome; original source bytes remain immutable and hashed. The renderer/disabled/DPI image ownership remains SvgButton. These are command illustrations, not authored document colors.


## Single-level lists (2026-12-09)

Original inline SVG paths provide compact bullet and decimal list artwork using the existing recolorable theme tokens. No new rendering widget or asset dependency is introduced.
