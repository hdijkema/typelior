# Private style-manager result API

edit_styles accepts a retained immutable Snapshot, selected definition identity and
borrowed GUI-thread Presentation. It returns an owned StyleChange (save, apply or
remove) or null on Cancel/Escape/close. The caller retains the snapshot revision and
selection, then commits one checked command; the dialog never owns or changes a
Document. New virtual preset drafts have id zero and a stable key. The API is
application-specific: ordinary reusable FLTK controls supply its widgets.

## Focused editors

The returned draft now includes accepted nested Font/Paragraph/Tabs changes. All
nested actions are private until the main result is committed; main Cancel discards
them. This refinement changes no result types, engine ABI or recovery payload.

Modify style now exposes direct formatting controls and uses a canonical contextual
preview. Main OK returns save/apply according to the real apply checkbox; it also
validates actual font use without committing a document. The underlying result
contract is unchanged; OS-font resource support requires engine SDK 0.3.1.

## Style-pane and raster qualification (2026-12-02)

edit_styles additionally accepts an optional stable selected_key and create flag. A key takes precedence over caret style identity, including virtual presets. create opens a new private draft; neither option publishes a live edit.
