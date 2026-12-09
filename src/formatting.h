// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/document.h>
#include <optional>

namespace typelior {
inline constexpr const char* document_font_families[]{"Liberation Serif", "Liberation Sans", "Liberation Mono"};
// Resolved values across touched paragraphs. Empty means mixed, not a default.
// This initial profile formats complete paragraphs, not character runs.
struct ParagraphFormat {
    std::size_t count = 0;
    std::optional<std::string> family, style;
    std::optional<turjan::StyleId> style_id;
    std::optional<turjan::Twips> size, before, after, left, right, first;
    std::optional<bool> bold, italic;
    std::optional<turjan::Alignment> alignment;
    std::optional<turjan::TextLine> underline, strike;
    std::optional<std::uint32_t> color, highlight;
    std::optional<turjan::ScriptPosition> script;
    std::optional<std::uint32_t> underline_color;
    std::optional<bool> shadow, outline, emboss, engrave, small_caps, all_caps, hidden;
    std::optional<std::int32_t> scale_percent;
    std::optional<turjan::Twips> tracking, baseline_raise;
    std::optional<turjan::KerningMode> kerning;
    std::optional<turjan::Twips> kerning_minimum;
    std::optional<turjan::LigatureMode> ligatures;
    std::optional<bool> page_break_before, keep_with_next, keep_lines, widow_control, contextual_spacing;
    std::optional<std::vector<turjan::Twips>> tabs;
    std::optional<turjan::LineSpacing> line_spacing;
};

// Only present properties change; an empty patch is a no-op. Origins change only
// for the character/layout property group actually overridden.
struct ParagraphFormatPatch {
    std::optional<std::string> family;
    std::optional<turjan::Twips> size, before, after, left, right, first;
    std::optional<bool> bold, italic;
    std::optional<turjan::Alignment> alignment;
    std::optional<turjan::TextLine> underline, strike;
    std::optional<std::uint32_t> color, highlight;
    std::optional<turjan::ScriptPosition> script;
    std::optional<std::uint32_t> underline_color;
    std::optional<bool> shadow, outline, emboss, engrave, small_caps, all_caps, hidden;
    std::optional<std::int32_t> scale_percent;
    std::optional<turjan::Twips> tracking, baseline_raise;
    std::optional<turjan::KerningMode> kerning;
    std::optional<turjan::Twips> kerning_minimum;
    std::optional<turjan::LigatureMode> ligatures;
    std::optional<bool> page_break_before, keep_with_next, keep_lines, widow_control, contextual_spacing;
    std::optional<std::vector<turjan::Twips>> tabs;
    std::optional<turjan::LineSpacing> line_spacing;
};
enum class ParagraphPreset { normal, heading1, heading2, title, subtitle, quote };
inline constexpr ParagraphPreset paragraph_presets[]{ParagraphPreset::normal, ParagraphPreset::heading1,
    ParagraphPreset::heading2, ParagraphPreset::title, ParagraphPreset::subtitle, ParagraphPreset::quote};

// goal: Resolve/apply paragraph-formatting policy without a GUI or another model.
// pre: Valid same-story body/cell range; owner thread for Document commands.
// result: Targets follow authored order, excluding a final paragraph at offset 0.
//         Reversed selections work. Intervening tables/cross-story ranges reject.
//         apply_* uses one atomic history entry; invalid input publishes nothing.
// internals: Snapshot queries and canonical Edit::set_style, preserving text/IDs
//            and live selections. Presets are copied values, not linked definitions.
std::vector<turjan::ParagraphId> paragraph_targets(const turjan::Snapshot& state, turjan::TextRange range);
// Body and nested table-cell paragraphs in authored reading order, not registry
// allocation order. Used by host style navigation/counting; no document mutation.
std::vector<turjan::ParagraphId> body_paragraphs(const turjan::Snapshot& state);
// Explicit canonical targets let structural cell selection retain paragraph scope.
ParagraphFormat paragraph_format_for(const turjan::Snapshot& state,const std::vector<turjan::ParagraphId>& targets);
void apply_format_to(turjan::Document&,const std::vector<turjan::ParagraphId>&,const ParagraphFormatPatch&);
void apply_preset_to(turjan::Document&,const std::vector<turjan::ParagraphId>&,ParagraphPreset);
void change_indent_to(turjan::Document&,const std::vector<turjan::ParagraphId>&,turjan::Twips);
ParagraphFormat paragraph_format(const turjan::Snapshot& state, turjan::TextRange range);
void apply_format(turjan::Document& document, turjan::TextRange range, const ParagraphFormatPatch& patch);
void apply_preset(turjan::Document& document, turjan::TextRange range, ParagraphPreset preset);
// Relative left indent uses 0..14400 twips, extended to retain an existing
// out-of-range value. An outward clamp is a no-op; inward steps retain precision.
void change_indent(turjan::Document& document, turjan::TextRange range, turjan::Twips delta);
// Bundled names first, followed by OS metadata in the native paginated build.
const std::vector<std::string>& font_families();
turjan::ParagraphStyle preset_style(ParagraphPreset preset);
// Stable preset keys are not translated. First application registers its definition
// atomically; existing definitions are reused, including user-edited/renamed values.
turjan::NamedStyle preset_definition(ParagraphPreset preset);
turjan::StyleId ensure_preset(turjan::Edit& edit, ParagraphPreset preset);

// Parse invariant point values (dot or Dutch comma), rounding to authored twips.
// Empty means keep existing/mixed; malformed/nonfinite/out-of-range input throws.
std::optional<turjan::Twips> parse_points(std::string_view text);
std::string point_text(std::optional<turjan::Twips> value);
} // namespace typelior
