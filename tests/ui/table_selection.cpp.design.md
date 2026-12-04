# table_selection.cpp (native application tests)

A private Application fixture runs after column-resize proof against the existing
synthetic two-by-two table. It exercises ribbon row/column/table commands, TSV and
non-authoring selection; actual left/top/corner gutter events; replacement context
hooks through right-click and Menu key; and the real host popup with timed Escape.
Callbacks receive stable owner/range IDs. Native clipboard is never read/written.

The properties probe edits automatic/physical width, alignment and title in the
actual modal window. It captures all three pages when requested, verifies one Undo
restores canonical width/properties, then checks Cancel preserves snapshot identity.
Timers are removed before callback contexts leave scope, and saved FLTK event
globals are restored. Captures use test-owned windows only. This regression boundary
is not a complete physical input/DPI/accessibility or multi-window stress campaign.

The host alignment/font actions are also exercised across the whole grid and
undone. A pending-layout probe verifies distribution is a safe no-op until current
geometry exists. Captures drain native events and request a full modal redraw
before reading each tab, so first-paint timing does not yield blank evidence.
