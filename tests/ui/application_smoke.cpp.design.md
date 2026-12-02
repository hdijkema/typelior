# Explicit synthetic application UI workflow

Application::run_smoke is the existing real-widget fixture moved out of main.cpp.
It owns stage diagnostics, semantic control lookup and explicit synthetic event
dispatch. Native test-support builds install NativeEvents for this call only;
normal startup never calls it. Test documents, optional captures and preferences
remain synthetic/isolated; no user recovery store or OS clipboard is opened.

The sequence invokes actual command/ribbon, chooser, modal, style/table/dock and
shared-window paths, validates canonical effects/history and closes its owned
windows. Paragraph probes cover all six line-spacing choices, cm/comma input,
native tabs and OptionalNumber values, private child/parent Cancel and Undo.
Font, style-list and existing interface regressions remain intact. Screenshot
paths are explicit and optional. Timers borrowing stack probes are removed before
their bindings expire. A failed stage reports synthetic selection positions/length.

The private Application declaration is shared through application.h; this file
does not define another controller or document. The qualified app target still
links diagnostic CLI implementations. These synthetic tests do not establish
physical keyboard/IME/focus/accessibility or Word-equivalence behavior.
