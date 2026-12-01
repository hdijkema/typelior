# Private style-property editing API

StylePropertyPage identifies the three implemented nested editors: font, paragraph
and tabs. edit_style_properties receives an owned main-dialog draft, immutable
snapshot and borrowed Presentation. OK replaces only its property group; Cancel/
Escape/close preserve the draft. There is no live Document or authored command.
style_draft_values resolves a private copy for validation/illustrative preview,
using a temporary identity only inside that copy. Engine validation/commit remains
in the host after the main style dialog is saved.

## Compact Font group and appearance

The optional selection flag reuses Font composition for direct selected text.
Absent means keep-existing there; ordinary style mode keeps per-property inheritance.
OK returns only a private character patch; Cancel/close leaves the draft unchanged.
