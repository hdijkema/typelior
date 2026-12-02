# Style-list controller contract

StyleEntry carries a copied NamedStyle, its canonical resolved ParagraphStyle,
usage count and host UI/action flags. StylePane composes existing native controls
and fltk-ribbon GalleryItem rows. It is application workflow, not another document
model or a new general-purpose widget. The host supplies stable-key commands.

Construction restores Fl_Group::current. The dock Host owns widget() and its
children. Destroy the controller before that Host; Presentation and the dispatch
target must outlive the controller. All calls require the FLTK GUI thread.
refresh returns false during a modal/grab, retaining its current widgets; retry
after the menu unwinds. layout updates rows after native dock/scroll geometry.
previews changes presentation only. menu returns whether a command was chosen;
its anchor must remain alive during native menu use. Commands copy the style key,
never retain a selected row pointer. The application queues document commands.

The current model supports paragraph styles only. No linked/character-style,
disjoint-selection or template persistence behavior is implied. Gallery membership,
preview/filter/order and docking are session UI state. See
[implementation](style_pane.cpp.design.md) and [workflow](../docs/DEVELOPMENT.md#styles-pane-and-shared-actions-2026-12-02).

## Table interaction and window placement (2026-12-02)

The controller now composes one native Fl_Table with fltk-cell renderers. Public workflow/lifetime contracts are unchanged; there are no GalleryItem or button widgets per row. The Host still owns widget(), and stable-key actions still queue at the application boundary.
