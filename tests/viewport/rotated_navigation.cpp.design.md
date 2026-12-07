# rotated_navigation.cpp

Synthetic regression using the installed writer and current engine SDK. Two real
FLTK windows own independent views of one document/session. Both rotations,
four zoom values, along/across arrows, reverse navigation and Shift selection run
400 cycles (1600 key events) per process. All arrows must preserve the identical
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
