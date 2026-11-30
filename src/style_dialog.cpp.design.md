# Managed style metadata, summaries and Format menu

Form owns its modal window, immutable snapshot, definition choices and one private
NamedStyle draft. Native controls edit name/base/next; summaries and a larger
illustrative paper preview show resolved font/paragraph values. The bottom-left
Format menu opens Font, Paragraph and Tabs through style_properties. Unsupported
borders/language/frame/numbering/shortcut entries are disabled and listed in the
capability map; no empty child windows imply support.

properties reads current metadata into a copy. A nested OK updates that copy;
Cancel preserves the original font/layout group. Main Save/Apply/Delete returns
one owned StyleChange; only the host's revision-checked command authors state.
Main Cancel discards accepted nested draft changes too. Stable callback bindings
outlive the modal loop, widgets are parent-owned and Presentation is borrowed on
the GUI thread. Errors retain the dialog/draft.

Actual definitions and virtual default-key presets supply choices. Names are
literal native menu entries and unique across existing/default choices. New is an
unsaved draft based on the selected existing identity; loading another saved style
replaces the draft. Keys/IDs remain untranslated. Dependent deletion rejects before
closing; engine validation repeats at the host boundary. Native preview fonts are
illustrative, while document layout/PDF remain canonical. Property controls and
tri-state mappings are documented in style_properties.cpp.design.md.

## Preview placement

Two native boxes compose paper border and an inset clearable white text area in
both themes. Bounded short sample text follows effective left/center/right alignment
(justified is illustrated as left, never reimplemented). Section headings restore
bold after palette application. These are native compositions, not new widget types.

The paper text area uses short sample lines and a bounded pixel size to retain
inset margins for larger font presets; actual document font size is unchanged.
