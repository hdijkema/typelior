# Modify-style composition and private draft

Form owns its modal window, retained immutable snapshot, definition choices and
one private NamedStyle. FLTK owns its heap child widgets; Presentation is borrowed
on the GUI thread. Fixed callback bindings remain alive through the modal loop.
StylePreview is destroyed before the window, detaching its borrowed image safely.

Properties contains saved/default style choices, name, supported Paragraph type,
base and next references. Direct formatting contains the entire available family
catalog, inherited/explicit point size, tri-state B/I, alignment SVG actions,
before/after spacing and relative indent controls. Base font/alignment explicitly
clear those overrides. sync_formatting preserves absent values as inherit/blank/
gray. read overlays direct controls onto the private draft; change and nested
properties both read first, so direct edits and child edits cannot lose each other.

Font/Paragraph/Tabs children edit copies through style_properties. Their OK updates
only a private group; child Cancel preserves it and main Cancel discards accepted
child changes too. Main OK validates names/references/geometry and actual font
rendering, then returns one owned StyleChange. The apply checkbox distinguishes
save from apply; virtual/new styles default to apply. Delete rejects dependent
definitions. Only main.cpp's captured-revision command authors state/history.
Invalid input retains the dialog/draft rather than closing it.

refresh_preview resolves the draft with the canonical graph resolver, renders a
white contextual sample through StylePreview and updates a readable font/layout/
base/next summary. Errors detach stale ink and display their message. Preview font
cache warming is the only resource side effect. The preview is fitted synthetic
content, not live-document text. See [preview design](style_preview.cpp.design.md).

Bottom-left Format retains real Font/Paragraph/Tabs entries. Borders, language,
frame, numbering and shortcut entries remain disabled pending actual semantics.
Type is currently Paragraph only; no fake template, gallery-membership or automatic
update controls are shown. Underline/color/effects are still future engine work.
Native smoke verifies direct size changes, nested cancellation and inheritance,
create/update/delete/undo; actual light/dark captures cover the composed window.

## Shared reusable font picker

The direct family control is now Fl_Font_Chooser rather than Fl_Choice, configured
with the inherited first choice and the same original family indexes. It shares
the app session MRU and canonical row preview adapter while the main draft remains
private. Filtering/cancel does not invoke refresh/author callbacks; one confirmed
choice updates that draft. Font/group labels and remaining metadata choices retain
their existing translated/ownership/validation contracts.

The flag-driven main loop uses a bounded 50 ms wait, matching nested dialogs and
the chooser, so callback completion does not depend on another native input event.

## Editable size dropdown

The compact size field is a native Fl_Input_Choice populated by configure_font_sizes.
Its internal menu publishes through the same refresh_preview callback as typing;
its empty value continues to inherit. The common field styling applies one native
frame and inset arrow. The font palette uses the component's corrected temporary
modal menu, so the active Modify style dialog remains its native owner.
Private draft, child Cancel/OK and final publication boundaries are unchanged.

## Style-pane and raster qualification (2026-12-02)

Form resolves a supplied selected_key before falling back to the caret style. create_style derives from the selected registered style, chooses a unique default name and retains sparse inherited properties. The pane can open this workflow directly. B/I and effect controls retain explicit inherit/on/off; matching the base does not erase a deliberate override.

Style/base/next lists and summaries use the same key-aware built-in style captions.
The editable Name field always shows the actual authored name. Translation therefore
never silently renames custom styles or a built-in that the user has renamed.

## Quick style indentation (2026-12-08)

The style draft uses the same extended toolbar range as direct paragraph commands, with int64 arithmetic before clamping. Imported negative side indents are retained until deliberately moved inward or replaced in the paragraph subdialog. Preview changes stay private until the parent style dialog saves.


## SDK 0.41 storage

Private style-validation/preview candidates explicitly detach the relevant shared registry or page-line vector before erase_if. The canonical source and other immutable snapshots remain unchanged.
