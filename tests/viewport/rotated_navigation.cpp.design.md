# rotated_navigation.cpp

Synthetic regression using the installed writer and current engine SDK. Two real
FLTK windows own independent views of one document/session. Both rotations,
four zoom values, along/across arrows, reverse navigation and Shift selection run
800 cycles (3200 key events) per process across both row-height profiles. All arrows must preserve the identical
source snapshot. Current layout is polled with a bounded deadline, never guessed
from a sleep or retained previous picture.

Each injection deliberately begins with a test-owned stale printable payload and
composition state. NativeEvents::key replaces those with a complete non-text
FLTK event and immediately restores the preceding globals. The fixture verifies
restoration and unchanged source, then exact/line-bounded cursor outcomes. It
never injects OS input, reads user documents/recovery or uses the system clipboard.

The first controlled run using incomplete injection changed source revision 1 to
2 and failed safely. After completing the event, the reverse-navigation assertion
found a real retained physical goal across explicit selection/rotation. Writer
0.1.16 clears that view-local goal in select(). Failure diagnostics retain only
synthetic positions/geometry and check availability before dereferencing layout.

This is native synthetic multi-window/zoom qualification, not physical keyboard,
IME, monitor DPI or general long-running large-document stress coverage.

The SDK 0.22.2 fixture covers both automatic compact and explicit 1600-twip
minimum-height profiles, doubling the campaign to 800 cycles / 3200 key events.
Next-column expectations come from actual first/last byte bounds of the second
visible shaped line, not an assumed LF at byte 6. Source preservation, exact
reverse/along movement, Shift anchors, both windows, rotations and zooms remain
required. The first-column break may occur within a word in the compact profile.
