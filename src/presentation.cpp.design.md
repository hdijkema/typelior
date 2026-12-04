# Built-in catalog and CSS execution

tr copies either the injected provider result or the selected Dutch/English ID.
language validates first, then replaces selection and clears an override. Unknown
tags leave state unchanged. This introduces no catalog search, process locale change,
gettext runtime or worker-thread state. Application explicitly reloads copied chrome.

apply parses the selected shared built-in stylesheet, reports its first concrete parse
diagnostic on failure, then applies the process palette and ordinary widget tree.
The same sheet is borrowed by existing CSS-aware controls. Document text/layout,
fonts and recovery snapshots are never modified. The native smoke checks real
labels, accented UTF-8 values, localized Cancel and theme/layout identity.

style_caption recognizes the six stable host preset key/name pairs. All other
names bypass catalog lookup, preserving user-authored names and renamed presets.
The actual preset definitions are checked against this mapping in native smoke.

## Shared menu correction (2026-12-04)

apply now parses FLTK_Css::theme_source(dark ? "dark" : "office") directly.
There is no local theme or ribbon overlay. Standard ribbon roles, menu metrics,
fields, borders and tab palettes therefore stay owned by fltk-css. Theme changes
still touch only GUI state and retain canonical snapshots/layout. Parsing failure
leaves the previous stylesheet/palette. Late menus receive the active shared
metrics through ordinary stylesheet application.
