# Host composition boundary

configure_font_chooser supplies family names, translations, shared session MRU and
an optional canonical preview callback to the standalone parent-owned widget.
inherit prepends a literal control choice for style-definition absence, retaining
the existing index contract. No widget or document is owned by this adapter.
The callback uses application-lifetime cache/catalog resources on the GUI thread.
Headless/non-paged consumers can retain native previews without renderer discovery.

configure_font_sizes populates an existing parent-owned Fl_Input_Choice with
the common point-size menu. It performs silent setup only. Callers retain callback,
validation, inheritance/mixed semantics and native editing ownership.
