# UI translation

Presentation::tr owns GUI string lookup. English source IDs remain the fallback;
the built-in Dutch table is in [translations.cpp](../src/translations.cpp).
language("en"/"nl") chooses a catalog and clears a previous injected callback.
Unsupported tags throw before changing either language or callback. A host-supplied
translator can still provide gettext or another existing service; there is no gettext
runtime dependency or external catalog search in this first Dutch delivery.

Application::language reloads copied widget/menu text and status. Original message
IDs are retained separately, so switching back does not translate an already translated
label. The native menu indexes/callbacks remain unchanged. Font chooser captions and
styles pane also reload. Property dialogs copy the current translations on construction;
color chooser components receive the same Presentation callback.

Ordinary startup reads the language preference, defaulting to nl; English is available
under Beeld/Taal. Language choices flush only host preferences. Synthetic smoke has
no preferences owner, starts in English and tests Dutch/English switching explicitly.
Document text, canonical styles, font family names, stored command labels and engine
identities are never rewritten to persist a UI language. UI presentation can translate
built-in style captions without changing their canonical names/keys.

The table stores UTF-8 message values with C++ universal character escapes for accented
characters, avoiding source/codepage ambiguity on Windows. Returned views borrow static
catalog entries; missing IDs borrow the caller's ID. Presentation immediately returns
an owned std::string, and native controls use copy_label/copy_tooltip/menu replace.
No translator is invoked from engine/recovery workers.

This catalog covers the current ribbon, menus, style controls and formatting dialogs.
Uncommon errors, native FLTK-owned alert captions and illustrative preview paragraphs
can still be English. Shared document windows have a separate caption audit pending.
Plural-aware formatting/external gettext tooling remain in the
[formatting plan](ROADMAP.md#formatting-formatting-dialogs-delivery-plan); these are not silently claimed as complete.

style_caption(key,name) limits built-in style-name translation to the exact original
preset key/name pair. Renamed or custom names bypass lookup, including names such as
Copy or Normal that also exist as GUI IDs. Tests compare all six actual preset
definitions with their captions and explicitly retain authored-name examples.
