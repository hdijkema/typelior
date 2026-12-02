# Private paragraph property API

edit_paragraph_properties and edit_tab_properties receive a caller-owned NamedStyle
draft, immutable snapshot and borrowed Presentation on the GUI thread. All inputs
outlive nested native modals. Validated OK replaces only layout or tabs; Cancel,
Escape and close leave the original draft unchanged.

Selection mode interprets absence as keep-existing; definition mode interprets it
as inheritance. No Document or persistence owner is passed to these functions.
The implementation composes ordinary native controls and canonical synthetic
StylePreview, using concrete property_dialog helpers. See
[execution/units](paragraph_properties.cpp.design.md).
