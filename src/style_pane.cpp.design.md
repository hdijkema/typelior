# Native style list and bounded previews

Data owns copied entries, Row bindings and optional StylePreview resources. The
dock Host owns the root Fl_Group, Fl_Scroll, footer controls and actual row widgets.
Row destruction detaches its borrowed image and callbacks before scroll->clear
deletes native children. Controller destruction restores the native scrollbar
callback and detaches other callbacks; the root must still be alive then.

refresh compares keys/names/resolved styles before rebuilding. Revision-only usage
changes update menus; selection changes update row state without rebuilding.
Rebuild filters used styles and optionally sorts names. It preserves canonical
style keys. Native row dropdowns and right-click/keyboard context menus use fill
for Apply, Update, Modify, Rename, Select next use, gallery membership and guarded
Delete. Dispatch copies keys; Application queues mutations until native popup
ownership has unwound. refresh refuses modal/grab rebuilds to protect menu pointers.

layout positions rows from the native scroll offset and dock content bounds. Only
visible preview rows load a private exact FontBinding/raster; offscreen resources
are released. Row names remain labels for the no-preview path. Preview masks are
invalidated by resolved style, width or screen scale changes. These synthetic
resources do not enter the document FontCatalog generation or LayoutSession.
The native scrollbar callback is chained, not replaced with another scroll model.
Docking, floating, drag/drop, splitters and owner-hide come from fltk-dock.

Show preview, Options and gallery membership are session-only. Native translation
copies labels/menu text, then rebuilds rows; the application label registry skips
dynamic children. Light/dark chrome uses Presentation; preview paper stays white.
The application smoke checks real commands, cancel, undo, private font generation,
dock/float/owner-close and captures both themes. Full Word styling, linked styles,
disjoint selection, persisted panel layout and non-Windows qualification remain open.
