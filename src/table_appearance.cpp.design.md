# Table appearance dialog

Composes existing FLTK choices, checks, shared color chooser buttons and optional
numbers. No reusable widget implementation lives here. The application owns the
modal stack, callbacks, RGB sample buffer and Fl_RGB_Image; parent owns controls.
The image is detached before stack resources die. All code runs on the GUI thread.

A captured immutable checkpoint supplies the current table and closed selected
rectangle. Untouched mixed shading controls preserve individual values. Shared
engine commands apply border scope, preset flags and cell shading. A private 3x3
synthetic document uses the same canonical layout/renderer for live examples.
Real document preflight occurs on OK, then expected-revision edit publishes once.
Cancel publishes nothing; readonly returns before opening. Invalid drafts stay open
with a translated error. Stale revision cannot overwrite concurrent changes.

Native table_selection campaign drives production controls, checks draft isolation,
accept/Undo/Cancel/readonly, and captures all three pages when requested. Model,
recovery and independent PDF tests cover the underlying data/rendering contract.

## Direct selection-aware ribbon actions

apply_table_borders reads the host's current pen and last scope, closes over the
active canonical table rectangle and authors shared logical edges. No borders
is explicit BorderLine::none, not an inherited/default pen. Weight choices map
points to integral twips. apply_table_shading changes only each selected owner's
background while retaining its foreground/pattern. Neither pen configuration nor
selection creates history; the applied operation creates one expected-revision
transaction and preserves source selection. The existing detailed dialog still
edits patterns and inherited style privately with Cancel/OK/preflight.
