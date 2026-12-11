# content_controls.cpp design

Application-owned modal editor for a local scalar control. The content context
menu supplies a stable FieldId, and the dialog resolves it from a held snapshot.
Text/date controls expose their displayed cache; dropdowns expose the declared
display choices plus the current saved value. Date metadata is explicit and never
derived from the wall clock or OS locale. Existing PropertyDialog/FLTK controls,
CSS, translations and ownership are reused; no new widget library is introduced.

Accept calls Edit::set_control_value at the expected document revision, keeping
source atom/ID/choices/formatting. Cancel has no document effect. Validation errors
leave the dialog open; stale revisions reject. The view refreshes through the normal
shared layout/session path. The real modal workflow is tested in owned app state
for cancellation, dropdown update, metadata preservation, Undo and source restoration.
Cell-level controls keep their ordinary directly editable cell paragraphs.
