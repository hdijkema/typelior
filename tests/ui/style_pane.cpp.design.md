# Style-list native interaction regression

The executable owns synthetic entries, native windows, fonts and artifact paths.
It never starts Application or reads recovery, system clipboard or user preferences.
The scale argument modifies FLTK scaling in this process only, not Windows settings.
CMake runs 100/125/150/200 percent cases serially.

Mouse events use window-local/root coordinates through Fl::handle. Native table
hit testing must dispatch the expected stable style key after size/move/float and
redock. Hover never authors an action; drag-out/release cancels. Native arrow menus
exercise Cancel and a real command without release double activation.
A bounded native timer retries menu keyboard dismissal across queued activation
events and is removed before its stack binding expires.

Actual client captures after hover/scroll must match a forced full repaint byte
for byte, retaining failure images. Scroll state and footer bounds stay stable
through refreshes. The mouse wheel must move visible rows. Cases also include a
narrow 190-by-180 floating window; optional footers collapse
instead of overlapping the list. Visible footer buttons keep native fixed heights.
Previews/theme changes preserve document font generation. 1000 styles retain a constant native
widget count. Synthetic PNG output is test-owned. This is native Windows/FLTK
qualification, not OS-level physical-input automation or Word/accessibility parity.
The first fixture failed on the old scroll-origin feedback; the next exposed the
generic dock's background erase during child-only damage.
## Native input boundary

The fixture raises/focuses only its owned window and drains native startup events.
NativeEvents filters real desktop pointer/key input and focus-loss remote clicks
inside this process. mouse()/wheel use explicit synthetic dispatch; menu decisions
are staged across native startup/selection turns. Each menu also receives a raw
100000-coordinate outside click, reproducing FLTK's Windows WM_KILLFOCUS path:
that unrequested input must be ignored, then the explicit Enter/Escape must act
once. This separates synthetic interaction coverage from physical OS-focus testing.

Native repaint captures now constrain each test-owned window to the current
monitor's logical work area, retaining frame/taskbar margins. A 200% wide/tall
request otherwise creates offscreen client pixels and a clipped Windows DC.
Initial and every moved/resized/floating fixture are fitted before comparison;
strict pixel equality and all hover/scroll/menu/resize checks remain unchanged.
This changes the fixture geometry only, not production style rendering.
