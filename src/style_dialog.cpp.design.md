# Native managed-paragraph-style dialog

Form owns its modal Fl_Double_Window, captured Snapshot, copied actual definitions,
virtual default presets and one NamedStyle draft. The window owns heap controls;
Form borrows pointers and owns five stable callback bindings. Presentation/GUI
thread outlive the modal call. No callbacks survive Form destruction.

The style choice loads copied properties, New creates an unsaved draft based on
the current existing style, and name/base/next/font/size/B/I/alignment/spacing/
indents/left-tab stops/page-break choices edit only that draft. Blank properties
and tri-state Inherit preserve absence; explicit Off remains false. Save/Apply
parse into owned optional fields and perform pure resolution against a private
state copy. The host validates names, keys, references, cycles and stale revisions
again in the canonical command. Delete returns the selected existing identity;
dependent-definition deletion can be rejected by the host. Cancel is side-effect-free.

Native choice replace preserves literal display names without parsing menu paths.
Labels are copied from tr; semantic keys/IDs remain untranslated. The font preview
uses native illustrative Times/Helvetica/Courier families and bounded size, not
canonical document shaping. The actual document and PDF use Turjan's supplied fonts.
Draft preview errors do not modify authored state. Switching the selected style
loads its saved draft; drafts are not autosaved. Save closes the dialog.

Current UI covers paragraph styles and three bundled fonts. Tabs are increasing
left stops in points, separated by semicolons; empty inherits and none clears.
Named character/list styles, linked direct-property masks, custom gallery flags,
templates, font enumeration and advanced pagination/decorations remain open.
Actual app smoke exercises private Cancel/light/dark captures, new/apply, rename/
size updates, deletion retaining ink and exact undo through these controls.

Draft name checks also reserve existing virtual default-preset names. Selecting
the matching preset edits it; creating a duplicate custom name is rejected inside
the dialog, retaining the draft. Dependent deletion also reports in the dialog
before returning; canonical validation still repeats in the host transaction.
