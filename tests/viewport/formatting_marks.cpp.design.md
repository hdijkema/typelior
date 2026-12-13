# Native formatting-mark qualification

This standalone Windows consumer uses only installed writer/engine public APIs,
a pinned bundled font and test-owned windows. NativeEvents injects events into
that test process; it does not operate the system clipboard or user windows.

The synthetic document combines spaces, a tab, LF, an empty paragraph, NBSP,
ordinary/rotated/nested cells and a trailing paragraph. At 75/100/150 percent,
scroll and independent shared views, captures verify visible marks with unchanged
snapshot/layout identities, selection, scroll and tile byte count. Disabling the
marks restores the exact original native pixels. Cluster-based regions check
space, tab, LF and empty paragraph markers; full-view captures show cell/rotated
examples. Dark workspace, selection/caret repaint, whitespace-only edits and Undo
compare local redraw against a forced full redraw.

The test calls make_current before fl_capture_window to capture the owned native
window with its correct graphics context. Generated PNG/PDF artifacts stay in the
explicit build output. Normal PageRenderer raster output is identical with the
view toggle on/off; independent PDF extraction separately verifies no diagnostic
glyphs. The CTest timeout is 40 seconds and RUN_SERIAL is mandatory.

This is bounded synthetic native evidence. It does not qualify every script,
physical input device, per-monitor DPI change or full Word marker parity. Hidden
text revealing and section/page-break banners are outside this increment.

## Undo failure evidence

The strict baseline-versus-Undo pixel assertion retains failure images for the
original baseline, partial result, repaint with retained tiles and forced fresh
rasterization. Evidence is written only into the explicit fixture directory.
A diagnostic redraw never changes the assertion's captured partial result or
allows a stale result to pass. This distinguishes overlay damage from stale tile
fringes without weakening exact equality.
