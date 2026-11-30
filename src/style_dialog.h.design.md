# Private style-manager result API

edit_styles accepts a retained immutable Snapshot, selected definition identity and
borrowed GUI-thread Presentation. It returns an owned StyleChange (save, apply or
remove) or null on Cancel/Escape/close. The caller retains the snapshot revision and
selection, then commits one checked command; the dialog never owns or changes a
Document. New virtual preset drafts have id zero and a stable key. The API is
application-specific: ordinary reusable FLTK controls supply its widgets.
