# Application chrome and translation ownership

Presentation owns a fltk-css stylesheet and an optional host translation callback.
tr returns a copied string, defaulting to the English message ID. A host may supply
gettext through that callback; no gettext runtime/catalog is bundled yet. Callback
and apply operations belong to the GUI thread. Application copies translated labels
into widgets and menu items, allowing runtime reload without borrowed string lifetime.

apply chooses the compiled Office light/dark CSS, updates the FLTK palette and
ordinary widgets. It changes chrome only, never the Document, font plan, LayoutResult
or PDF output. The native smoke checks real label reload and theme/layout identity.

## Borrowed stylesheet for native ribbon controls

stylesheet() exposes a non-owning reference for existing Fl_Css_Widget adapters.
Application declares Presentation before its native windows, so stylesheet lifetime
extends past all borrowing controls. Parsing still happens in apply; controls use
that same current sheet during hover/checked/active drawing on the GUI thread.
