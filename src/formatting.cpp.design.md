# Paragraph target, summary and command implementation

paragraph_targets resolves each endpoint through paragraph_story and the owning
Story::blocks, validates UTF-8 byte boundaries and normalizes logical order. The
half-open paragraph-start rule is applied after reversal. No paragraph registry
ordering or cross-cell text flattening substitutes for authored topology.

paragraph_format visits those paragraphs once. common seeds on the first paragraph
only, clears a differing optional value and never repopulates it after a later
agreement. Each font/style/layout property is independent. This prevents a mixed
selection from falsely adopting the final paragraph's value.

apply_format captures one source snapshot and applies optional changes to copies
of its resolved styles in one Document transaction. Absent properties remain intact;
only a touched provenance group becomes direct. Core validates every result before
publication, so failures cannot leave an earlier paragraph partly formatted.

preset_style owns six concrete host presets using the checked-in Serif/Sans faces.
apply_preset copies the selected definition into all touched paragraphs, preserving
each explicit page boundary and retaining canonical IDs/text. Definitions are not
stored as shared named-style objects, so modifying one later does not rewrite
existing documents. change_indent uses widened arithmetic, preserves relative
differences and skips unchanged clamped values before setting direct origin.

parse_points replaces decimal comma with dot, uses locale-independent from_chars,
checks finite/Twips bounds before rounding and treats blank as no override.
point_text formats two twip-precision decimals then trims trailing zeros. No process
locale is changed. No fonts, GUI, storage or background mutation is involved.

tests/model/formatting.cpp consumes the same source as the app and checks authored
behavior/history, not an alternate implementation. Mixed character runs, linked
style definitions and layout preflight are outside this initial policy layer.

## Paragraph presets and direct character overrides

Preset application now clears each touched paragraph's direct character spans in
the same transaction as replacing defaults/layout, retaining explicit page breaks.
Ordinary paragraph spacing/alignment patches preserve direct text values. The app
routes family/size/B/I controls to TextEditor instead of this whole-paragraph policy;
this module remains the explicit paragraph/default/preset layer.

## Managed styles, SDK 0.3

apply_preset now registers/reuses immutable preset keys on demand and applies actual document definitions in one transaction. Non-Normal initial presets use Normal as next style. Existing edited/renamed definitions are respected. paragraph_format reports common/mixed definition ID separately from display name.

font_families uses the host FontCatalog only under TYPELIOR_PAGED_PREVIEW. Otherwise
its static three-family vector keeps headless builds deterministic and independent
of DirectWrite/GUI. Pure authored paragraph policy remains unchanged; loading bytes
and refreshing background resources belong to the app boundary.

## Compact Font group and appearance

Paragraph fallback applies appearance fields only when present and marks character
provenance. Paginated Typelior instead routes character selections through TextEditor;
no additional text model or document renderer is introduced.

## Font tab and effect delivery (2026-12-01)

Paragraph fallback commands preserve unmentioned new properties, apply explicit
false/color values and mark the character origin only when a character patch is present.
Canonical engine validation remains the publication boundary.

## Style-pane and raster qualification (2026-12-02)

append_body recursively visits canonical story blocks, descending table cells at their authored positions. body_paragraphs never uses paragraph registry allocation order. Headless styles tests cover a table inserted before an already allocated later paragraph and a nested table.

## Book character typography (2026-12-02)

paragraph_format independently aggregates the five new properties; apply_format forwards present values and records direct character origin. Direct character selection still uses TextEditor, while paragraph geometry remains scoped to its own targets.

## Shared Paragraph dialog (2026-12-02)

paragraph_format independently aggregates page-break and tab values over existing half-open/story-local targets. apply_format forwards present values, marks only the layout group direct, rejects a requested page break in a cell inside the private atomic edit, and preserves references/text and unmentioned values. Unsupported mixed groups remain a host command error.

## Paragraph/architecture increment (2026-12-02)

paragraph_format aggregates LineSpacing independently; apply_format forwards present values and marks the layout group direct inside one atomic same-story edit. No UI units/dropdown indexes enter the engine.

## Paragraph pagination (2026-12-03)

Mixed selection aggregates each pagination flag independently. apply_format changes only specified flags in one canonical document edit and marks the layout group direct. Named-style inheritance remains engine-owned.

## Structural tables (2026-12-04)

Ordinary range wrappers delegate to explicit-target implementations. Structural callers supply TextEditor recursive selected paragraphs so aggregate/style/alignment/indent operations cannot silently affect just the first cell. No cross-story TextRange is constructed; nested block order remains canonical.

## Relative indentation of imported outdents (2026-12-08)

change_indent_to uses widened arithmetic and the usual 0..14400 toolbar interval extended to retain each existing outside value. An outward step at an already negative value is a no-op; an inward step adds 240 twips without snapping to zero. Explicit paragraph patches can author signed side indents. History and mixed selections retain the existing atomic edit boundary.

## Contextual paragraph commands (2026-12-09)

Aggregate contextual_spacing across touched targets with the existing mixed-state rule; apply present true/false and mark the layout group direct. The stored spacing amounts are retained, and one atomic edit/Undo covers the command. No widget or neighbor geometry enters this module.


## Explicit ligature policy (2026-12-09)

Query aggregation, direct paragraph patching and provenance checks include ligatures. It remains a character property, never a paragraph spacing rule or typed ligature Unicode replacement.


## Host note formatting regression (2026-12-10)

paragraph_targets now admits footnote/endnote stories as well as body/cells. Ribbon/status querying and paragraph commands use the same local owned block traversal. Reversed/half-open scope and cross-story/table rejection are unchanged; text-box and page-break limits do not expand.


## Header/image integration

Header paragraph targets are admitted alongside body/cell/note contexts. The actual host ribbon/status regression covers selection, formatting and edit/save/reopen instead of relying only on standalone widget tests.


## Memo compatibility increment (qualified Windows profile)

Owned text-box stories accept the same story-local selected/typing formatting operations as headers and notes. Cross-story selections remain rejected; no frame content is moved into the body.


## Book compatibility increment (Windows profile qualified)

Footer text uses the same host formatting target boundary as other independently editable stories. Application file policy and engine ownership remain unchanged.


## Immediate input refinement (SDK 0.41)

Single-paragraph formatting targets validate both UTF-8 endpoints directly after
story membership resolution. They avoid scanning the whole body block sequence.
Multi-paragraph selections retain the existing half-open/table-boundary policy.
