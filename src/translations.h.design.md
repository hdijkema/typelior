# Built-in Dutch catalog contract

dutch_translation is a private, stateless string-view lookup with no FLTK dependency.
It returns a process-lifetime Dutch value when found, otherwise the unchanged caller
view. The caller must not retain an unknown borrowed ID beyond its original lifetime.
No allocation, mutation, IO or worker callback is involved. English source IDs are
case-sensitive. Presentation immediately copies the result into an owned string.
See [translation module](../docs/TRANSLATION.md).
