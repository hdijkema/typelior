# Actual ribbon style regression

Application::test_style_gallery runs inside the existing synthetic native smoke.
It registers/applies Heading 2, copies actual RGB pixels, changes family, size,
underline, tracking and authored red ink, then checks document and ribbon output.
An unchanged typing revision must retain the same cached image. Undo/Redo restore
prior pixels; changing an inherited base ink must refresh the child. Resizing a
tile must regenerate at the new logical width. Synthetic edits are undone.

This test exercises Application status/invalidation and the production canonical
renderer, not a second preview implementation. It needs a display and bundled
fonts, uses no user preferences/documents/clipboard, and owns no FLTK child widget.
Pixel presence/change assertions do not claim Word raster identity or physical
mouse/keyboard/accessibility qualification. Non-paginated builds skip raster checks.

A separate 80px Heading 1 sample checks that fitted names occupy one ink band,
not two wrapped lines. Fitting is presentation-only; the test's authored heading
still retains its actual definition size and typography.
