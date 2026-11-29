# Original application ribbon icons

Defines small original SVG strings for Paste, Table and Delete table. These are
application presentation assets, separate from the generic ribbon and document
engine. No Microsoft icon artwork or external image download is used.

The host passes markup to reusable fltk-toolbar::SvgButton, whose SVG code copies
and rasterizes it with owned active/disabled images and DPI/theme refresh. The
static strings live for the process lifetime. Icons carry no callback, storage or
document semantics. Light/dark/native smoke captures qualify their actual rendering.
