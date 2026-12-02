# Focused nested native style dialogs

Dialog owns one native modal window, OK/Cancel actions and a simple wait/validation
loop. Its window owns heap controls. Stack callback functions/borrowed contexts
live through the nested event loop; none are retained by a document or worker.
The parent style manager passes a copied NamedStyle, so nested cancellation never
partially modifies the main draft. OK changes one property group only.

Font uses the shared installed/bundled family catalog, optional point size,
reusable tri-state Bold/Italic and canonical StylePreview. Off/on/mixed map to false/true/
absence. Gray dash plus translated tooltip/legend means inherit; inherited false
is never confused with explicit false. Preview uses the actual font bytes and
Turjan shaping/layout/raster, not approximate native Times/Helvetica/Courier.
OK validates actual rendering before replacing the private character draft.

Paragraph edits inherited alignment, before/after spacing and side/first indents,
plus tri-state page break. Empty values inherit. Pure draft resolution validates
styles before OK. Advanced pagination/line spacing are not represented by inert
controls. Tabs uses a native browser, position field and Set/Delete/Clear all;
positive values are sorted/unique. A separate native inheritance checkbox preserves
the distinction between absent and explicitly empty stops. Current scope is left
stops in points, not decimal/right/center/bar tabs or leaders.

Ordinary momentary buttons notify on release, avoiding double Set/Delete actions.
Inputs/choices update draft previews on change. Validation errors retain the nested
draft and show a translated alert. Main/child Cancel, all three editors and actual
optional engine values are qualified in Typelior's synthetic native app smoke.
Light/dark captures visually qualify gray states, labels and placement. Font
resource replacement/variation support now requires SDK 0.3.1; these controls add
no authored properties or payload versions. Unsupported effects remain unimplemented.

## Nested picker composition

Font uses the same reusable chooser with inherited first option, canonical previews
and shared session MRU. A nested chooser is a menu within the parent style modal;
closing it restores the live parent without publishing a draft. The synthetic app
probe opens/cancels it before editing Font values and verifies modal identity.
Existing child/main OK/Cancel and optional-value semantics remain unchanged.

The flag-driven modal wait is bounded to 50 ms so completion from a host/timer
callback cannot remain blocked waiting for an unrelated native input message.

## Compact Font group and appearance

Font adds none/single/double underline/strike, one normal/super/sub position and
RGB/auto highlight/color inputs with canonical preview. Empty differs from explicit
auto. Selection mode changes inherit captions to keep-existing. Complete read
validation precedes returning a draft; intermediate invalid input can show a preview
diagnostic without publishing. Host decides named-style versus direct application.

## Grouped Font dialog and nested color editing

Native Fl_Box captions/lines visually separate Typeface, Effects, Colors and Preview;
they do not introduce a custom group widget. Family/size/B/I share the upper area,
effects are adjacent and the sample is centered at a useful natural size. Existing
native controls retain labels, values, callbacks and private draft semantics.

Color fields preserve explicit #RRGGBB/auto/empty semantics. Adjacent reusable palette
buttons update these private fields and the same preview; parent OK remains the only
publication boundary. Cancel at either level retains the original definition or
selection. Resolved draft ink supplies highlighter contrast. Translators/callback
functions live through all nested dialogs and no engine property is added here.

## Editable size dropdown and nested palettes

Font/Style font uses a native Fl_Input_Choice for points, with the shared point
menu and free editing. Empty retains inherit/keep-existing; decimal comma input,
existing bounds and private preview validation are preserved. The unchanged
on_change callback handles both native menu selection and text edits. Font/color
component popups are temporary modal menus above this dialog and restore it on
close. No host-specific z-order workaround or engine/schema change is added.

## Font tab and effect delivery (2026-12-01)

The Font tab composes expanded Fl_Font_Chooser, an editable point input with visible
size list, and a native four-face browser/output. Font family indexes stay compatible
with inheritance; unresolved typed families reject. Text-color and underline-color
buttons edit private optional RGB values; an independent graphic underline menu uses
owned SVG images retained until after the modal dies. Highlight is deliberately absent
and its existing property is preserved. Three columns of tri-state effects share one
private read/preview path. Strike/script pairs share one optional enum, while
caps/relief pairs exclude conflicting flags when enabled. Reset returns font controls to
inherit/keep. Only OK returns a validated character patch; Cancel discards every
intermediate edit.

## Book character typography (2026-12-02)

The existing native Fl_Tabs owns a functional Advanced page: editable scale/presets, signed spacing/position via direction plus magnitude, kerning policy and independent minimum. read overlays a private draft; update resolves and renders both previews, updates enabled controls and shows validation errors. Reset clears all five overrides. Only validated OK copies the character patch; both Cancel levels remain private.

## Shared Paragraph dialog (2026-12-02)

paragraph_dialog owns a local NamedStyle copy, native grouped fields, a context StylePreview and nested Tabs callback. read maps first-line/hanging plus magnitude to signed twips; update validates/resolves and renders a synthetic sample. Nested Tabs only updates current.layout.tabs, so Paragraph Cancel cannot mutate its caller. OK returns only layout. tabs_dialog now translates its inherit checkbox/title for direct keep-existing mode. No new custom widget/engine rule is introduced.
