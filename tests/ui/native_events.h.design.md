# Synthetic native fixture input boundary

NativeEvents owns a process-local FLTK event dispatcher registration on the GUI
thread. It preserves any preceding dispatcher and restores it in its destructor;
only one boundary may exist. It never installs an OS hook, reads global input or
changes another process. Normal application startup does not construct it.

Real desktop keyboard/pointer events are ignored by test windows while native
paint, focus, layout and sizing continue. send(event,window) authorizes exactly one
outer synthetic Fl::handle dispatch; it consumes that authorization before calling
FLTK, so input arriving inside a blocking popup's nested loop remains isolated.
Explicit widget handle/callback paths remain available for dialog probes. A failed
dispatch restores authorization before propagating its exception.

This matters on Windows: FLTK's WM_KILLFOCUS path synthesizes a remote menu click,
otherwise cancelling a fixture popup when the user changes applications. Tests
still exercise real FLTK menus/widgets and native drawing, but do not claim
physical keyboard/IME/OS-focus qualification from synthetic events. Tests remain
sequential and captures need an available display. The app smoke and style-pane
fixture use this helper; expected Escape/Cancel decisions are explicitly injected.

## Complete non-text key injection

Native polling can update FLTK's global payload before the dispatch boundary
ignores desktop input. Changing e_keysym alone is therefore not a complete key:
Windows compose() may treat the stale text as a printable edit. NativeEvents::key
sets FL_KEYDOWN, key/original-key, modifiers, empty text/zero length and reset
composition for exactly one widget handler. It restores every changed field on
success or exception. It is test-process machinery, not a production input hook.
The rotated fixture deliberately contaminates incoming text/composition to prove
that arrows never author a source revision, then checks restoration.


## Immediate input refinement (SDK 0.41)

The text() helper injects one complete fixture-owned ASCII text payload directly
into a widget and restores every changed FLTK event/composition global on normal
and exceptional exits. It emits no system keyboard event and supports the widget
latency campaign and actual-host typing probe.
