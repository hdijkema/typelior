# Concrete private modal helpers

property_ui::Dialog owns a native window and its OK/Cancel action state. show ends
construction, applies Presentation and makes the window modal. accepted runs the
native wait loop; error reports invalid confirmed input and resets the action for
another attempt. The host owns the caller's draft; this helper never publishes it.

Inline option/input/choice/boolean helpers create ordinary parent-owned controls.
boolean/optional preserve inherit/on/off. on_change borrows a stack function object
whose lifetime covers the complete nested modal and does not outlive its widget.
These are shared concrete composition helpers for Font and Paragraph, not a
dialog framework or public generic widget library. Reusable numeric/chooser widgets
remain in their independent component repositories.

## Scoped native appearance

The window reuses Fl_Css_Widget<Fl_Double_Window> solely for the properties CSS class;
free_position preserves the window-manager placement policy of the former size-only
constructor. Presentation applies the shared theme. Scoped 13px text, 24px inputs/
choices and 22px checks leave ribbon/document typography untouched. Inactive tab
color correction lives in reusable fltk-css, not a local replacement tab widget.
