# Native style table controller

Data owns copied entries, Row metadata and bounded resource-only StylePreview
images. The dock Host owns a root Fl_Group, one native Fl_Table adapter and four
footer controls. There is no widget per row/cell. Destroy the controller before
the Host; callbacks borrow Data only on the GUI thread.

List::draw_cell consumes rectangles from Fl_Table. fltk-cell renders the name/image,
paragraph marker and menu-arrow columns. Native table geometry is the only
authority for scrolling, resizing and hit testing. List::handle routes actual
press/release pairs by native row/column and copies the stable key. Hover redraws
old/new rows; dragging outside cancels. Arrow and right-click share the same native
menu as ribbon context hooks. Keyboard focus/navigation does not author a style.
Host dispatch queues document edits until the menu unwinds.

rebuild changes metadata and native row count/heights, not widget parenting.
refresh rejects modal/grab changes and preserves native scroll state when metadata
is unchanged. layout explicitly positions the table and bounded footer controls
only when their bounds change. The root group has no automatic resizable child;
its native movement plus the dock resize hook update this explicit layout.
Very small panes hide footer buttons, and then the preview toggle if needed,
reserving usable cells instead of overlapping/clipping controls. They return when
space permits; context menu/style commands remain available from the table/ribbon.
Table/inner-scroll framing must remain unfilled, since Fl_Table redraws only damaged
cells; generic CSS must not wipe their unaffected neighbors. Palette indexes keep
cell text/arrows legible in both themes.

Visible preview cells privately load exact fonts and render names without a dummy
widget. Offscreen images are released at CONTEXT_STARTPAGE; width/height/DPI changes
invalidate them. Host font generation and canonical document/layout remain unchanged.
Menus copy their labels/keys and retain no row image pointer.

The former scroll-group implementation added four pixels to the scroll origin
each refresh, causing a feedback drift. Its manual widget movement also left stale
paint/hit bounds. The table removes that second geometry model. A separate generic
fltk-dock correction preserves content during child-only damage.

tests/ui/style_pane.cpp exercises real dispatch/menu hits, hover, scroll, drag
cancellation, size/move/float/redock, themes and previews at four process-local
DPI scales. Partial pixels must exactly equal a full repaint. A 1000-style registry
retains the same native widget count. Character/linked styles, persistent pane
preferences, accessibility and non-Windows qualification remain open.

Localized row names/previews use Presentation::style_caption(key,name). Only
unchanged built-in preset names are translated; custom and renamed names remain
authored text. This presentation change never changes row identities or commands.
