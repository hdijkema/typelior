// SPDX-License-Identifier: LGPL-3.0-or-later
#include "formatting.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_catalog.h"
#endif
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>

namespace typelior {
using namespace turjan;
namespace {
void append_body(const DocumentState& state,StoryId story,std::vector<ParagraphId>& result) {
    for (const auto& block : find_story(state,story).blocks) {
        if (block.kind == BlockKind::paragraph) result.push_back(block.id);
        else for (auto cell : find_table(state,block.id).cells) append_body(state,cell,result);
    }
}
template<class T> void common(std::optional<T>& result, const T& value, bool first) {
    if (first) result = value;
    else if (result && *result != value) result.reset();
}
}

// Traverse authored blocks rather than registry order, including nested cells.
std::vector<ParagraphId> body_paragraphs(const Snapshot& state) {
    if (!state) throw std::invalid_argument("Style navigation needs a document snapshot");
    std::vector<ParagraphId> result; append_body(*state,body_story,result); return result;
}

// Headless policy stays deterministic; only the UI build discovers OS metadata.
const std::vector<std::string>& font_families() {
#ifdef TYPELIOR_PAGED_PREVIEW
    return font_catalog().families();
#else
    static const std::vector<std::string> families{"Liberation Serif", "Liberation Sans", "Liberation Mono"};
    return families;
#endif
}

// The half-open endpoint policy matches native paragraph alignment commands.
// Resolve blocks, never storage-registry adjacency, to retain table boundaries.
std::vector<ParagraphId> paragraph_targets(const Snapshot& state, TextRange range) {
    if (!state) throw std::invalid_argument("Formatting needs a document snapshot");
    const auto owner = paragraph_story(*state, range.first.position.paragraph);
    if (owner != paragraph_story(*state, range.last.position.paragraph)) throw std::invalid_argument("Formatting cannot cross stories/cells");
    const auto& story = find_story(*state, owner);
    if (story.kind != StoryKind::body && story.kind != StoryKind::table_cell &&
        story.kind != StoryKind::footnote && story.kind != StoryKind::endnote && story.kind != StoryKind::header && story.kind != StoryKind::footer && story.kind != StoryKind::text_box)
        throw std::invalid_argument("Unsupported formatting story");
    if(range.first.position.paragraph==range.last.position.paragraph) {
        const auto& text=find_paragraph(*state,range.first.position.paragraph).text;
        for(const auto anchor:{range.first,range.last}) {
            const auto at=anchor.position.byte_offset;
            if(at>text.size() || (at<text.size() && (static_cast<unsigned char>(text[at])&0xc0)==0x80)) throw std::invalid_argument("Formatting endpoint splits UTF-8");
        }
        return {range.first.position.paragraph};
    }
    const auto& blocks = story.blocks;
    auto locate = [&](Position at) {
        const auto& text = find_paragraph(*state, at.paragraph).text;
        if (at.byte_offset > text.size() || (at.byte_offset < text.size() && (static_cast<unsigned char>(text[at.byte_offset]) & 0xc0) == 0x80))
            throw std::invalid_argument("Formatting endpoint splits UTF-8");
        return std::find(blocks.begin(), blocks.end(), Block{BlockKind::paragraph, at.paragraph});
    };
    auto first = locate(range.first.position), last = locate(range.last.position);
    if (first == blocks.end() || last == blocks.end()) throw std::invalid_argument("Formatting paragraph is missing");
    if (first > last || (first == last && range.first.position.byte_offset > range.last.position.byte_offset)) {
        std::swap(first, last); std::swap(range.first, range.last);
    }
    if (first != last && range.last.position.byte_offset == 0) --last;
    std::vector<ParagraphId> result;
    for (auto block = first; block <= last; ++block) {
        if (block->kind != BlockKind::paragraph) throw std::invalid_argument("Paragraph formatting cannot cross a table");
        result.push_back(block->id);
    }
    return result;
}

// Mixed property state is independent per property; it must not inherit the first
// paragraph's value after later paragraphs disagree.
ParagraphFormat paragraph_format(const Snapshot& state, TextRange range) { return paragraph_format_for(state,paragraph_targets(state,range)); }
ParagraphFormat paragraph_format_for(const Snapshot& state,const std::vector<ParagraphId>& targets) {
    ParagraphFormat result;
    for (auto id : targets) {
        const auto& paragraph = find_paragraph(*state, id);
        const auto& style = paragraph.style;
        const bool first = result.count++ == 0;
        common(result.style_id, paragraph.style_definition, first);
        common(result.family, style.character.family, first); common(result.size, style.character.size, first);
        common(result.style, style.name, first); common(result.bold, style.character.bold, first); common(result.italic, style.character.italic, first);
        common(result.scale_percent,style.character.scale_percent,first); common(result.tracking,style.character.tracking,first);
        common(result.baseline_raise,style.character.baseline_raise,first); common(result.kerning,style.character.kerning,first);
        common(result.kerning_minimum,style.character.kerning_minimum,first); common(result.ligatures,style.character.ligatures,first);
        common(result.alignment, style.layout.alignment, first);
        common(result.before, style.layout.space_before, first); common(result.after, style.layout.space_after, first);
        common(result.left, style.layout.left_indent, first); common(result.right, style.layout.right_indent, first);
        common(result.first, style.layout.first_line_indent, first);
        common(result.keep_with_next,style.layout.keep_with_next,first);
        common(result.contextual_spacing,style.layout.contextual_spacing,first);
        common(result.keep_lines,style.layout.keep_lines,first);
        common(result.widow_control,style.layout.widow_control,first);
        common(result.page_break_before,style.layout.page_break_before,first); common(result.tabs,style.layout.tabs,first); common(result.line_spacing,style.layout.line_spacing,first);
    }
    return result;
}

// Preserve unmentioned properties and references. Core validates the whole draft
// before a single publication, including an invalid later target.
void apply_format(Document& document, TextRange range, const ParagraphFormatPatch& patch) { apply_format_to(document,paragraph_targets(document.snapshot(),range),patch); }
void apply_format_to(Document& document,const std::vector<ParagraphId>& targets, const ParagraphFormatPatch& patch) {
    const auto source = document.snapshot();
    document.edit("Paragraph formatting", [&](Edit& edit) {
        for (auto id : targets) {
            auto style = find_paragraph(*source, id).style;
            if (patch.family) style.character.family = *patch.family;
            if (patch.size) style.character.size = *patch.size;
            if (patch.bold) style.character.bold = *patch.bold;
            if (patch.italic) style.character.italic = *patch.italic;
            if (patch.underline) style.character.underline = *patch.underline;
            if (patch.strike) style.character.strike = *patch.strike;
            if (patch.color) style.character.color = *patch.color;
            if (patch.highlight) style.character.highlight = *patch.highlight;
            if (patch.script) style.character.script = *patch.script;
            if (patch.underline_color) style.character.underline_color = *patch.underline_color;
            if (patch.shadow) style.character.shadow = *patch.shadow;
            if (patch.outline) style.character.outline = *patch.outline;
            if (patch.emboss) style.character.emboss = *patch.emboss;
            if (patch.engrave) style.character.engrave = *patch.engrave;
            if (patch.small_caps) style.character.small_caps = *patch.small_caps;
            if (patch.all_caps) style.character.all_caps = *patch.all_caps;
            if (patch.hidden) style.character.hidden = *patch.hidden;
            if (patch.scale_percent) style.character.scale_percent = *patch.scale_percent;
            if (patch.tracking) style.character.tracking = *patch.tracking;
            if (patch.baseline_raise) style.character.baseline_raise = *patch.baseline_raise;
            if (patch.kerning) style.character.kerning = *patch.kerning;
            if (patch.kerning_minimum) style.character.kerning_minimum = *patch.kerning_minimum;
            if (patch.ligatures) style.character.ligatures = *patch.ligatures;
            if (patch.alignment) style.layout.alignment = *patch.alignment;
            if (patch.before) style.layout.space_before = *patch.before;
            if (patch.after) style.layout.space_after = *patch.after;
            if (patch.left) style.layout.left_indent = *patch.left;
            if (patch.right) style.layout.right_indent = *patch.right;
            if (patch.first) style.layout.first_line_indent = *patch.first;
            if(patch.page_break_before) {
                if(*patch.page_break_before && paragraph_story(*source,id)!=body_story)
                    throw std::invalid_argument("Page breaks inside a table cell are not supported yet");
                style.layout.page_break_before=*patch.page_break_before;
            }
            if(patch.tabs) style.layout.tabs=*patch.tabs;
            if(patch.line_spacing) style.layout.line_spacing=*patch.line_spacing;
            if(patch.keep_with_next) style.layout.keep_with_next=*patch.keep_with_next;
            if(patch.contextual_spacing) style.layout.contextual_spacing=*patch.contextual_spacing;
            if(patch.keep_lines) style.layout.keep_lines=*patch.keep_lines;
            if(patch.widow_control) style.layout.widow_control=*patch.widow_control;
            if (patch.family || patch.size || patch.bold || patch.italic || patch.underline || patch.strike || patch.color || patch.highlight || patch.script || patch.underline_color || patch.shadow || patch.outline || patch.emboss || patch.engrave || patch.small_caps || patch.all_caps || patch.hidden || patch.scale_percent || patch.tracking || patch.baseline_raise || patch.kerning || patch.kerning_minimum || patch.ligatures) style.character_origin = StyleOrigin::direct;
            if (patch.alignment || patch.before || patch.after || patch.left || patch.right || patch.first || patch.page_break_before || patch.tabs || patch.line_spacing || patch.keep_with_next || patch.keep_lines || patch.widow_control || patch.contextual_spacing) style.layout_origin = StyleOrigin::direct;
            edit.set_style(id, style);
        }
    });
}

// These initial named presets resolve directly to persisted paragraph values;
// changing a preset definition does not silently rewrite older documents.
ParagraphStyle preset_style(ParagraphPreset preset) {
    ParagraphStyle style;
    style.character_origin = StyleOrigin::named_style; style.layout_origin = StyleOrigin::named_style;
    switch (preset) {
    case ParagraphPreset::normal: break;
    case ParagraphPreset::heading1:
        style.name = "Heading 1"; style.character = {"Liberation Sans", 400, true, false};
        style.layout.space_before = 240; style.layout.space_after = 120; break;
    case ParagraphPreset::heading2:
        style.name = "Heading 2"; style.character = {"Liberation Sans", 300, true, false};
        style.layout.space_before = 200; style.layout.space_after = 80; break;
    case ParagraphPreset::title:
        style.name = "Title"; style.character = {"Liberation Sans", 560, false, false}; style.layout.space_after = 240; break;
    case ParagraphPreset::subtitle:
        style.name = "Subtitle"; style.character = {"Liberation Serif", 320, false, true}; style.layout.space_after = 160; break;
    case ParagraphPreset::quote:
        style.name = "Quote"; style.character.italic = true;
        style.layout.left_indent = 240; style.layout.right_indent = 240; style.layout.space_before = 120; style.layout.space_after = 120; break;
    default: throw std::invalid_argument("Unknown paragraph preset");
    }
    return style;
}

// Convert default UI presets into immutable-key, editable document definitions.
NamedStyle preset_definition(ParagraphPreset preset) {
    const auto value = preset_style(preset);
    NamedStyle result;
    result.key = "preset-" + std::to_string(static_cast<unsigned>(preset)); result.name = value.name;
    result.character = {value.character.family, value.character.size, value.character.bold, value.character.italic};
    result.layout = {value.layout.alignment, value.layout.space_before, value.layout.space_after,
        value.layout.left_indent, value.layout.right_indent, value.layout.first_line_indent, value.layout.tabs, value.layout.page_break_before};
    return result;
}

// Register on use, never rewrite an existing document merely by opening a dialog.
StyleId ensure_preset(Edit& edit, ParagraphPreset preset) {
    auto definition = preset_definition(preset);
    for (const auto& existing : edit.state().styles) if (existing.key == definition.key) return existing.id;
    if (preset != ParagraphPreset::normal) definition.next = ensure_preset(edit, ParagraphPreset::normal);
    return edit.add_named_style(std::move(definition));
}

// Retain an explicit page boundary when replacing formatting; a style selection
// must not accidentally remove an authored section-opening break.
void apply_preset(Document& document, TextRange range, ParagraphPreset preset) { apply_preset_to(document,paragraph_targets(document.snapshot(),range),preset); }
void apply_preset_to(Document& document,const std::vector<ParagraphId>& targets, ParagraphPreset preset) {
    const auto source = document.snapshot();
    document.edit("Apply paragraph style", [&](Edit& edit) {
        const auto definition = ensure_preset(edit, preset);
        for (auto id : targets) edit.apply_named_style(id, definition);
    });
}

// Relative indent keeps differences across a mixed selection; clamp the authored
// toolbar range without overflowing. Preserve preexisting negative outdents;
// the Paragraph dialog can author them. Layout still enforces usable width.
void change_indent(Document& document, TextRange range, Twips delta) { change_indent_to(document,paragraph_targets(document.snapshot(),range),delta); }
void change_indent_to(Document& document,const std::vector<ParagraphId>& targets, Twips delta) {
    const auto source = document.snapshot();
    document.edit("Change paragraph indent", [&](Edit& edit) {
        for (auto id : targets) {
            auto style = find_paragraph(*source, id).style;
            const auto next = static_cast<Twips>(std::clamp<std::int64_t>(std::int64_t(style.layout.left_indent) + delta, std::min<Twips>(0,style.layout.left_indent), std::max<Twips>(14400,style.layout.left_indent)));
            if (next == style.layout.left_indent) continue;
            style.layout.left_indent = next;
            style.layout_origin = StyleOrigin::direct; edit.set_style(id, style);
        }
    });
}

// Locale-independent authored points, accepting a decimal comma without treating
// it as a thousands separator. Reject invalid/overflow input before casting.
std::optional<Twips> parse_points(std::string_view input) {
    const auto first = input.find_first_not_of(" \t");
    if (first == std::string_view::npos) return {};
    std::string text(input.substr(first, input.find_last_not_of(" \t") - first + 1));
    std::replace(text.begin(), text.end(), ',', '.');
    double value = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || !std::isfinite(value) ||
        value * 20 < std::numeric_limits<Twips>::min() || value * 20 > std::numeric_limits<Twips>::max())
        throw std::invalid_argument("Enter a valid point value");
    return static_cast<Twips>(std::llround(value * 20));
}

std::string point_text(std::optional<Twips> value) {
    if (!value) return {};
    char buffer[48];
    const auto result = std::to_chars(buffer, buffer + sizeof buffer, *value / 20., std::chars_format::fixed, 2);
    std::string text(buffer, result.ptr);
    while (text.back() == '0') text.pop_back();
    if (text.back() == '.') text.pop_back();
    return text;
}
} // namespace typelior
