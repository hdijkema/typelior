// SPDX-License-Identifier: LGPL-3.0-or-later
#include "checkpoint_codec.h"
#include <algorithm>
#include <functional>
#include <bit>
#include <iomanip>
#include <sstream>
#include <unordered_set>

namespace typelior {
using namespace turjan;
namespace {
constexpr std::size_t maximum_bytes = 64 * 1024 * 1024;
struct Encoder {
    std::vector<unsigned char> bytes;
    void number(std::uint64_t value) { for (int i = 0; i < 8; ++i) { bytes.push_back(static_cast<unsigned char>(value & 255)); value >>= 8; } }
    void integer(std::int32_t value) { number(std::bit_cast<std::uint32_t>(value)); }
    void text(std::string_view value) { number(value.size()); bytes.insert(bytes.end(), value.begin(), value.end()); }
    // Pixel payloads are binary, independently bounded from UTF-8 strings.
    void blob(std::span<const std::uint8_t> value) {
        if (bytes.size() > maximum_bytes - 8 || value.size() > maximum_bytes - 8 - bytes.size())
            throw std::length_error("Checkpoint exceeds 64 MiB");
        number(value.size()); bytes.insert(bytes.end(), value.begin(), value.end());
    }
    void anchor(Anchor value) { number(value.position.paragraph); number(value.position.byte_offset); number(static_cast<unsigned>(value.affinity)); }
    // v30 owns marker appearance as one complete resolved style, independently
    // of paragraph/run legacy extensions. Every field has one symmetric decoder.
    void marker(const NoteMarker& marker) {
        const auto& c=marker.style;text(c.family);integer(c.size);number(c.bold);number(c.italic);
        number(static_cast<unsigned>(c.underline));number(static_cast<unsigned>(c.strike));number(c.color);number(c.highlight);
        number(static_cast<unsigned>(c.script));number(c.underline_color);
        for(bool flag:{c.shadow,c.outline,c.emboss,c.engrave,c.small_caps,c.all_caps,c.hidden}) number(flag);
        integer(c.scale_percent);integer(c.tracking);integer(c.baseline_raise);number(static_cast<unsigned>(c.kerning));integer(c.kerning_minimum);
        number(static_cast<unsigned>(c.ligatures));number(marker.gap);
    }
};
struct Decoder {
    std::span<const unsigned char> bytes;
    std::size_t offset = 0;
    std::uint64_t number() {
        if (bytes.size() - offset < 8) throw std::invalid_argument("Truncated checkpoint number");
        std::uint64_t value = 0;
        for (int i = 0; i < 8; ++i) value |= std::uint64_t(bytes[offset++]) << (i * 8);
        return value;
    }
    std::int32_t integer() {
        const auto value = number();
        if (value > 0xffffffff) throw std::invalid_argument("Invalid checkpoint integer");
        return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(value));
    }
    std::size_t count() {
        const auto value = number();
        if (value > 100000 || value > (bytes.size() - offset) / 8) throw std::invalid_argument("Invalid checkpoint count");
        return static_cast<std::size_t>(value);
    }
    unsigned kind(unsigned maximum) {
        const auto value = number();
        if (value > maximum) throw std::invalid_argument("Invalid checkpoint enumeration");
        return static_cast<unsigned>(value);
    }
    bool flag() { return kind(1) != 0; }
    std::uint32_t dimension() {
        const auto value = number();
        if (!value || value > 8192) throw std::invalid_argument("Invalid checkpoint image dimension");
        return static_cast<std::uint32_t>(value);
    }
    // Return a borrowed bounded byte span; ImageData copies it before publication.
    std::span<const std::uint8_t> blob() {
        const auto size = number();
        if (size > bytes.size() - offset) throw std::invalid_argument("Truncated checkpoint image pixels");
        const auto value = bytes.subspan(offset, static_cast<std::size_t>(size));
        offset += static_cast<std::size_t>(size);
        return value;
    }
    std::string text() {
        const auto size = number();
        if (size > 8 * 1024 * 1024 || size > bytes.size() - offset) throw std::invalid_argument("Invalid checkpoint string");
        std::string value(reinterpret_cast<const char*>(bytes.data() + offset), static_cast<std::size_t>(size));
        offset += static_cast<std::size_t>(size);
        return value;
    }
    Anchor anchor() {
        Anchor result{{number(), static_cast<std::size_t>(number())}};
        result.affinity = static_cast<Affinity>(kind(1));
        return result;
    }
    // Decode the complete v30 value privately; normal model validation rejects
    // invalid typography before the checkpoint can be published.
    NoteMarker marker() {
        NoteMarker marker;auto& c=marker.style;c.family=text();c.size=integer();c.bold=flag();c.italic=flag();
        c.underline=static_cast<TextLine>(kind(17));c.strike=static_cast<TextLine>(kind(2));c.color=kind(automatic_color);c.highlight=kind(automatic_color);
        c.script=static_cast<ScriptPosition>(kind(2));c.underline_color=kind(automatic_color);
        c.shadow=flag();c.outline=flag();c.emboss=flag();c.engrave=flag();c.small_caps=flag();c.all_caps=flag();c.hidden=flag();
        c.scale_percent=integer();c.tracking=integer();c.baseline_raise=integer();c.kerning=static_cast<KerningMode>(kind(2));c.kerning_minimum=integer();
        c.ligatures=static_cast<LigatureMode>(kind(16));marker.gap=flag();return marker;
    }
};
}

// Fields are explicit and ordered. Snapshots are immutable throughout worker IO.
std::vector<unsigned char> encode_checkpoint(const DocumentCheckpoint& checkpoint) {
    if (!checkpoint.state) throw std::invalid_argument("Missing checkpoint");
    const auto& s = *checkpoint.state;
    const auto images = std::count_if(s.objects.begin(), s.objects.end(), [](const auto& object) { return bool(object.image); });
    const auto styled = std::count_if(s.paragraphs.begin(), s.paragraphs.end(), [](const auto& p) { return !p->characters.empty(); });
    auto extra = [](const CharacterStyle& c) {
        return c.underline != TextLine::none || c.strike != TextLine::none || c.color != automatic_color ||
            c.highlight != automatic_color || c.script != ScriptPosition::normal;
    };
    bool extended = false;
    for (const auto& p : s.paragraphs) {
        extended |= extra(p->style.character);
        for (const auto& span : p->characters) extended |= extra(span.style);
    }
    for (const auto& style : s.styles) {
        const auto& c = style.character;
        extended |= bool(c.underline || c.strike || c.color || c.highlight || c.script);
    }
    auto advanced = [](const CharacterStyle& c) {
        return c.underline > TextLine::double_line || c.underline_color != automatic_color ||
            c.shadow || c.outline || c.emboss || c.engrave || c.small_caps || c.all_caps || c.hidden;
    };
    bool effects = false;
    for (const auto& p : s.paragraphs) {
        effects |= advanced(p->style.character);
        for (const auto& span : p->characters) effects |= advanced(span.style);
    }
    for (const auto& style : s.styles) {
        const auto& c = style.character;
        effects |= bool(c.underline_color || c.shadow || c.outline || c.emboss || c.engrave || c.small_caps || c.all_caps || c.hidden);
        effects |= c.underline && *c.underline > TextLine::double_line;
    }
    auto typography_value=[](const CharacterStyle& c) {
        return c.scale_percent!=100 || c.tracking || c.baseline_raise || c.kerning!=KerningMode::font_default || c.kerning_minimum;
    };
    bool typography=false;
    for(const auto& p:s.paragraphs) {
        typography |= typography_value(p->style.character);
        for(const auto& span:p->characters) typography |= typography_value(span.style);
    }
    for(const auto& definition:s.styles) {
        const auto& c=definition.character;
        typography |= bool(c.scale_percent || c.tracking || c.baseline_raise || c.kerning || c.kerning_minimum);
    }
    for(const auto& story:s.stories) {
        if(story.kind!=StoryKind::table_cell && story.cell_options!=CellOptions{}) throw std::invalid_argument("Only table cells have cell options");
        validate_cell_margins(story.margins);
        if(story.kind!=StoryKind::table_cell && story.margins!=CellMargins{}) throw std::invalid_argument("Only table cells have custom margins");
    }
    auto section_headers=[](const std::optional<SectionProperties>& section) {return section && (section->header || section->first_header || section->even_header || section->header_distance!=720);};
    std::function<bool(const MathNode&)> extended_math=[&](const MathNode& node) {
        if(node.kind>MathKind::function) return true;
        return std::any_of(node.children.begin(),node.children.end(),extended_math);
    };
    std::unordered_set<const ImageData*> resources;bool shared_images=false;
    for(const auto& object:s.objects) if(object.image && !resources.insert(object.image.get()).second) shared_images=true;
    const bool floating_tables=std::any_of(s.tables.begin(),s.tables.end(),[](const auto& t) {return t.properties.placement.has_value();});
    const bool large_features=floating_tables || shared_images || std::any_of(s.styles.begin(),s.styles.end(),[](const auto& style) {return style.layout.auto_before || style.layout.auto_after || style.layout.background;}) ||
        std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {const auto& layout=p->style.layout;return layout.auto_before || layout.auto_after || layout.background!=automatic_color;});
    const bool margin_frames=large_features || s.auto_hyphenation || std::any_of(s.objects.begin(),s.objects.end(),[](const auto& object) {return object.geometry.relative_to_margin || object.geometry.flip_horizontal;});
    const bool science_features=margin_frames || !s.font_alternates.empty() || std::any_of(s.objects.begin(),s.objects.end(),[&](const auto& object) {return !object.external_image.empty() || (object.math && extended_math(*object.math));}) ||
        std::any_of(s.styles.begin(),s.styles.end(),[](const auto& style) {return style.layout.suppress_auto_hyphens.has_value();}) ||
        std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {return p->style.layout.suppress_auto_hyphens;});
    const bool column_features=science_features || s.page.columns!=TextColumns{} ||
        (s.final_section && s.final_section->page.columns!=TextColumns{}) ||
        std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {return p->section_end && p->section_end->page.columns!=TextColumns{};});
    const bool report_features=column_features || !s.indexes.empty() || section_headers(s.final_section) ||
        std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[&](const auto& p) {return section_headers(p->section_end);}) ||
        std::any_of(s.fields.begin(),s.fields.end(),[](const auto& field) {return field.control.has_value();}) ||
        std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) {return story.control.has_value();});
    const bool book_features=report_features || s.mirror_margins || std::any_of(s.objects.begin(),s.objects.end(),[](const auto& o) {const auto& g=o.geometry;return g.rotation || g.inset_left || g.inset_top || g.inset_right || g.inset_bottom || g.wrap_left || g.wrap_top || g.wrap_right || g.wrap_bottom || g.border!=CellBorder{BorderLine::none,10,0x1000000} || g.background!=0x1000000;}) || s.final_section.has_value() || std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {return p->section_end.has_value() || p->text.find('\f')!=std::string::npos;}) || std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) {return story.kind==StoryKind::footer;});
    const bool review_features=book_features ||!s.properties.empty() || s.first_header!=body_story || s.different_first_header || std::any_of(s.objects.begin(),s.objects.end(),[](const auto& o) {return o.geometry.relative_to_page || bool(o.math);}) || std::any_of(s.fields.begin(),s.fields.end(),[](const auto& f) {return f.inline_value;}) ||std::any_of(s.lists.begin(),s.lists.end(),[](const auto& list) {return list.root || list.level || list.marker.has_value();}) ||
        std::any_of(s.styles.begin(),s.styles.end(),[](const auto& style) {return style.list.has_value() || style.layout.auto_space_dn.has_value() || style.layout.baseline_alignment.has_value();}) ||
        std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {return !p->style.layout.auto_space_dn || p->style.layout.baseline_alignment;});
    const bool header_images=review_features ||std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {return !p->style.layout.aligned_tabs.empty();}) || std::any_of(s.styles.begin(),s.styles.end(),[](const auto& style) {return style.layout.aligned_tabs.has_value();}) || s.header!=body_story || s.header_distance!=720 || std::any_of(s.objects.begin(),s.objects.end(),[](const auto& o) {return (o.kind==AnchoredKind::image && o.inline_reference) || !o.title.empty() || !o.description.empty();});
    const bool note_markers=header_images ||std::any_of(s.objects.begin(),s.objects.end(),[](const auto& o) {return o.note_marker.has_value();});
    const bool note_policy=note_markers || s.notes!=NoteSettings{};
    const bool inline_notes=note_policy || std::any_of(s.objects.begin(),s.objects.end(),[](const auto& o) {return o.inline_reference;});
    const bool endnotes=inline_notes || std::any_of(s.objects.begin(),s.objects.end(),[](const auto& o) {return o.kind==AnchoredKind::endnote;}) ||
        std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) {return story.kind==StoryKind::endnote;});
    const bool ligatures=endnotes || std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {
        return p->style.character.ligatures!=LigatureMode::font_default || std::any_of(p->characters.begin(),p->characters.end(),[](const auto& run) {return run.style.ligatures!=LigatureMode::font_default;});
    }) || std::any_of(s.styles.begin(),s.styles.end(),[](const auto& definition) {return definition.character.ligatures.has_value();});
    const bool numbering=ligatures || !s.lists.empty();
    const bool hyperlinks=numbering || std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) { return !p->hyperlinks.empty(); });
    const bool contextual_spacing=hyperlinks || std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) { return p->style.layout.contextual_spacing; }) ||
        std::any_of(s.styles.begin(),s.styles.end(),[](const auto& definition) { return definition.layout.contextual_spacing.has_value(); });
    const bool outline_levels=contextual_spacing || std::any_of(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) { return p->style.layout.outline_level!=9; }) ||
        std::any_of(s.styles.begin(),s.styles.end(),[](const auto& definition) { return definition.layout.outline_level.has_value(); });
    const bool cell_options=outline_levels || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& t) { return t.properties.cell_margins!=CellMargins{}; }) ||
        std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) {
            const auto& o=story.cell_options;
            return !o.wrap_text || o.fit_text || (story.kind==StoryKind::table_cell && o.inherit_margins!=(story.margins==CellMargins{}));
        });
    const bool split_rows=cell_options || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& t) { return std::any_of(t.row_heights.begin(),t.row_heights.end(),[](const auto& h) { return h.allow_split; }); });
    const bool keep_tables=split_rows || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& table) { return table.properties.keep_together; });
    const bool repeating_headers=keep_tables || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& table) { return table.header_rows!=0; });
    for(const auto& table:s.tables) validate_table_headers(table);
    const bool cell_direction=repeating_headers || std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.text_direction!=CellTextDirection::horizontal; });
    for(const auto& story:s.stories) {
        if(static_cast<unsigned>(story.text_direction)>2 || (story.kind!=StoryKind::table_cell && story.text_direction!=CellTextDirection::horizontal)) throw std::invalid_argument("Invalid cell text direction");
    }
    const bool table_appearance=cell_direction || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& table) {
        const auto& p=table.properties;
        return !table.borders.empty() || p.style!=TableStyle::grid || p.header_row || p.total_row || p.first_column || p.last_column || p.banded_rows || p.banded_columns;
    }) || std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.shading!=CellShading{}; });
    for(const auto& story:s.stories) {
        validate_cell_shading(story.shading);
        if(story.kind!=StoryKind::table_cell && story.shading!=CellShading{}) throw std::invalid_argument("Only table cells have shading");
    }
    for(const auto& table:s.tables) { validate_table_borders(table); validate_table_properties(table.properties); }
    const bool table_geometry=table_appearance || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& table) { return table.properties.relative_width || table.properties.right_to_left; }) ||
        std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.margins!=CellMargins{}; });
    const bool row_heights=table_geometry || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& table) { return !table.row_heights.empty(); });
    for(const auto& table:s.tables) validate_table_heights(table);
    const bool cell_alignment=row_heights || std::any_of(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.vertical_alignment!=CellVerticalAlignment::top; });
    if(cell_alignment) for(const auto& story:s.stories) {
        if(story.kind!=StoryKind::table_cell && story.vertical_alignment!=CellVerticalAlignment::top) throw std::invalid_argument("Only table cells have vertical alignment");
        if(static_cast<unsigned>(story.vertical_alignment)>2) throw std::invalid_argument("Invalid cell vertical alignment");
    }
    const bool table_spans=cell_alignment || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& t) { return !t.spans.empty(); });
    const bool table_properties=table_spans || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& t) { return t.properties!=TableProperties{}; });
    const bool table_widths=table_properties || std::any_of(s.tables.begin(),s.tables.end(),[](const auto& t) { return !t.column_widths.empty(); });
    bool paragraph_flow=table_widths;
    for(const auto& p:s.paragraphs) paragraph_flow |= p->style.layout.keep_with_next || p->style.layout.keep_lines || p->style.layout.widow_control;
    for(const auto& definition:s.styles) paragraph_flow |= definition.layout.keep_with_next.has_value() || definition.layout.keep_lines.has_value() || definition.layout.widow_control.has_value();
    bool paragraph_spacing=paragraph_flow;
    for(const auto& p:s.paragraphs) paragraph_spacing |= p->style.layout.line_spacing!=LineSpacing{};
    for(const auto& definition:s.styles) paragraph_spacing |= definition.layout.line_spacing.has_value();
    // v8 extends the complete v7 profile; earlier documents keep their old bytes.
    typography |= paragraph_spacing;
    effects |= typography;
    extended |= effects;
    Encoder e;
    e.text("TypeliorCheckpoint"); e.number(floating_tables ? 39 : large_features ? 38 : margin_frames ? 37 : science_features ? 36 : column_features ? 35 : report_features ? 34 : book_features ? 33 : review_features ? 32 : header_images ? 31 : note_markers ? 30 : note_policy ? 29 : inline_notes ? 28 : endnotes ? 27 : ligatures ? 26 : numbering ? 25 : hyperlinks ? 24 : contextual_spacing ? 23 : outline_levels ? 22 : cell_options ? 21 : split_rows ? 20 : keep_tables ? 19 : repeating_headers ? 18 : cell_direction ? 17 : table_appearance ? 16 : table_geometry ? 15 : row_heights ? 14 : cell_alignment ? 13 : table_spans ? 12 : table_properties ? 11 : table_widths ? 10 : paragraph_flow ? 9 : paragraph_spacing ? 8 : typography ? 7 : effects ? 6 : extended ? 5 : !s.styles.empty() ? 4 : styled ? 3 : images ? 2 : 1); e.number(checkpoint.next_id);
    e.number(s.revision);
    for (const auto v : {s.page.width, s.page.height, s.page.margin_left, s.page.margin_right, s.page.margin_top, s.page.margin_bottom}) e.integer(v);
    e.number(s.paragraphs.size());
    for (const auto& p : s.paragraphs) {
        e.number(p->id); e.text(p->text);
        const auto& style = p->style;
        e.text(style.name); e.text(style.character.family); e.integer(style.character.size);
        e.number(style.character.bold); e.number(style.character.italic);
        const auto& l = style.layout;
        e.number(static_cast<unsigned>(l.alignment));
        for (const auto v : {l.space_before, l.space_after, l.left_indent, l.right_indent, l.first_line_indent}) e.integer(v);
        e.number(l.tabs.size()); for (const auto tab : l.tabs) e.integer(tab);
        e.number(l.page_break_before);
        e.number(static_cast<unsigned>(style.character_origin)); e.number(static_cast<unsigned>(style.layout_origin));
    }
    e.number(s.stories.size());
    for (const auto& story : s.stories) {
        e.number(story.id); e.number(static_cast<unsigned>(story.kind)); e.number(story.owner); e.number(story.blocks.size());
        for (const auto& block : story.blocks) { e.number(static_cast<unsigned>(block.kind)); e.number(block.id); }
    }
    e.number(s.tables.size());
    for (const auto& t : s.tables) {
        e.number(t.id); e.number(t.rows); e.number(t.columns); e.number(t.cells.size());
        for (auto id : t.cells) e.number(id);
    }
    e.number(s.objects.size());
    for (const auto& o : s.objects) {
        e.number(o.id); e.number(static_cast<unsigned>(o.kind)); e.number(o.anchor); e.number(o.content);
        for (const auto v : {o.geometry.x, o.geometry.y, o.geometry.width, o.geometry.height}) e.integer(v);
        e.number(static_cast<unsigned>(o.geometry.wrap)); e.integer(o.geometry.z_order); e.number(o.next_frame);
    }
    e.number(s.bookmarks.size());
    for (const auto& b : s.bookmarks) { e.number(b.id); e.text(b.name); e.anchor(b.range.first); e.anchor(b.range.last); }
    e.number(s.fields.size());
    for (const auto& f : s.fields) { e.number(f.id); e.number(static_cast<unsigned>(f.kind)); e.anchor(f.at); e.number(f.target); }
    if (extended || images || styled || !s.styles.empty()) {
        e.number(images);
        std::unordered_map<const ImageData*,ObjectId> retained;
        for (const auto& object : s.objects) if (object.image) {
            e.number(object.id);
            if(large_features) {const auto [resource,fresh]=retained.emplace(object.image.get(),object.id);e.number(fresh ? 0 : resource->second);if(!fresh) continue;}
            e.number(object.image->width()); e.number(object.image->height()); e.blob(object.image->pixels());
        }
    }
    if (extended || styled || !s.styles.empty()) {
        e.number(styled);
        for (const auto& p : s.paragraphs) if (!p->characters.empty()) {
            e.number(p->id); e.number(p->characters.size());
            for (const auto& span : p->characters) {
                e.number(span.first); e.number(span.last); e.text(span.style.family); e.integer(span.style.size);
                e.number(span.style.bold); e.number(span.style.italic);
            }
        }
    }
    if (extended || !s.styles.empty()) {
        e.number(s.styles.size());
        for (const auto& style : s.styles) {
            e.number(style.id); e.text(style.key); e.text(style.name); e.number(style.based_on); e.number(style.next);
            auto number = [&](const auto& value) { e.number(bool(value)); if (value) e.integer(static_cast<std::int32_t>(*value)); };
            e.number(bool(style.character.family)); if (style.character.family) e.text(*style.character.family);
            number(style.character.size); number(style.character.bold); number(style.character.italic);
            number(style.layout.alignment); number(style.layout.space_before); number(style.layout.space_after);
            number(style.layout.left_indent); number(style.layout.right_indent); number(style.layout.first_line_indent);
            e.number(bool(style.layout.tabs));
            if (style.layout.tabs) { e.number(style.layout.tabs->size()); for (auto tab : *style.layout.tabs) e.integer(tab); }
            number(style.layout.page_break_before);
        }
        const auto linked = std::count_if(s.paragraphs.begin(), s.paragraphs.end(), [](const auto& p) { return p->style_definition != 0; });
        e.number(linked);
        for (const auto& p : s.paragraphs) if (p->style_definition) {
            e.number(p->id); e.number(p->style_definition); e.number(bool(p->page_break_override));
            if (p->page_break_override) e.number(*p->page_break_override);
        }
    }
    // v5 appends appearance records to the existing v4 profile. Legacy-only
    // documents retain their exact prior encoder/version without a migration.
    if (extended) {
        auto appearance = [&](const CharacterStyle& c) {
            e.number(static_cast<unsigned>(c.underline)); e.number(static_cast<unsigned>(c.strike));
            e.number(c.color); e.number(c.highlight); e.number(static_cast<unsigned>(c.script));
            if (effects) {
                e.number(c.underline_color);
                for (bool flag : {c.shadow,c.outline,c.emboss,c.engrave,c.small_caps,c.all_caps,c.hidden}) e.number(flag);
            }
            if(typography) {
                e.integer(c.scale_percent); e.integer(c.tracking); e.integer(c.baseline_raise);
                e.number(static_cast<unsigned>(c.kerning)); e.integer(c.kerning_minimum);
            }
        };
        e.number(s.paragraphs.size());
        for (const auto& p : s.paragraphs) {
            e.number(p->id); appearance(p->style.character); e.number(p->characters.size());
            for (const auto& span : p->characters) appearance(span.style);
        }
        e.number(s.styles.size());
        for (const auto& style : s.styles) {
            e.number(style.id);
            auto value = [&](const auto& property) { e.number(bool(property)); if (property) e.number(static_cast<std::uint32_t>(*property)); };
            const auto& c = style.character;
            value(c.underline); value(c.strike); value(c.color); value(c.highlight); value(c.script);
            if (effects) {
                value(c.underline_color); value(c.shadow); value(c.outline); value(c.emboss); value(c.engrave);
                value(c.small_caps); value(c.all_caps); value(c.hidden);
            }
            if(typography) {
                auto signed_value=[&](const auto& v) { e.number(bool(v)); if(v) e.integer(*v); };
                signed_value(c.scale_percent); signed_value(c.tracking); signed_value(c.baseline_raise);
                value(c.kerning); signed_value(c.kerning_minimum);
            }
        }
    }
    if(paragraph_spacing) {
        auto spacing=[&](const LineSpacing& value) { e.number(static_cast<unsigned>(value.rule)); e.integer(value.value); };
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) { e.number(p->id); spacing(p->style.layout.line_spacing); }
        e.number(s.styles.size());
        for(const auto& definition:s.styles) {
            e.number(definition.id); e.number(definition.layout.line_spacing.has_value());
            if(definition.layout.line_spacing) spacing(*definition.layout.line_spacing);
        }
    }
    if(paragraph_flow) {
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) {
            e.number(p->id); e.number(p->style.layout.keep_with_next); e.number(p->style.layout.keep_lines); e.number(p->style.layout.widow_control);
        }
        e.number(s.styles.size());
        for(const auto& definition:s.styles) {
            e.number(definition.id);
            for(const auto& flag : {definition.layout.keep_with_next,definition.layout.keep_lines,definition.layout.widow_control}) {
                e.number(flag.has_value()); if(flag) e.number(*flag);
            }
        }
    }
    if(table_widths) {
        e.number(s.tables.size());
        for(const auto& table : s.tables) {
            validate_table_widths(table);
            e.number(table.id); e.number(table.column_widths.size());
            for(auto width : table.column_widths) e.integer(width);
        }
    }
    if(table_properties) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) {
            e.number(table.id); e.number(static_cast<unsigned>(table.properties.alignment)); e.integer(table.properties.left_indent);
            e.text(table.properties.title); e.text(table.properties.description);
        }
    }
    if(table_spans) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) {
            e.number(table.id); e.number(table.spans.size());
            for(const auto& a:table.spans) { e.number(a.row); e.number(a.column); e.number(a.rows); e.number(a.columns); }
        }
    }
    if(cell_alignment) {
        e.number(std::count_if(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; }));
        for(const auto& story:s.stories) if(story.kind==StoryKind::table_cell) { e.number(story.id); e.number(static_cast<unsigned>(story.vertical_alignment)); }
    }
    if(row_heights) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) {
            e.number(table.id); e.number(table.row_heights.size());
            for(const auto& height:table.row_heights) { e.number(static_cast<unsigned>(height.rule)); e.integer(height.value); }
        }
    }
    if(table_geometry) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) { e.number(table.id); e.integer(table.properties.relative_width); e.number(table.properties.right_to_left); }
        e.number(std::count_if(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; }));
        for(const auto& story:s.stories) if(story.kind==StoryKind::table_cell) {
            e.number(story.id); for(auto value:{story.margins.top,story.margins.right,story.margins.bottom,story.margins.left}) e.integer(value);
        }
    }
    if(table_appearance) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) {
            e.number(table.id); const auto& p=table.properties; e.number(static_cast<unsigned>(p.style));
            for(bool flag:{p.header_row,p.total_row,p.first_column,p.last_column,p.banded_rows,p.banded_columns}) e.number(flag);
            e.number(table.borders.size());
            for(const auto& edge:table.borders) { e.number(edge.horizontal); e.number(edge.row); e.number(edge.column); e.number(static_cast<unsigned>(edge.style.line)); e.integer(edge.style.width); e.number(edge.style.color); }
        }
        e.number(std::count_if(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; }));
        for(const auto& story:s.stories) if(story.kind==StoryKind::table_cell) { e.number(story.id); e.number(story.shading.background); e.number(story.shading.foreground); e.number(static_cast<unsigned>(story.shading.pattern)); }
    }
    if(cell_direction) {
        e.number(std::count_if(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; }));
        for(const auto& story:s.stories) if(story.kind==StoryKind::table_cell) { e.number(story.id); e.number(static_cast<unsigned>(story.text_direction)); }
    }
    if(repeating_headers) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) { e.number(table.id); e.number(table.header_rows); }
    }
    if(keep_tables) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) { e.number(table.id); e.number(table.properties.keep_together); }
    }
    if(split_rows) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) {
            e.number(table.id); e.number(table.rows);
            for(std::size_t row=0;row<table.rows;++row) e.number(table_row_height(table,row).allow_split);
        }
    }
    if(cell_options) {
        e.number(s.tables.size());
        for(const auto& table:s.tables) {
            e.number(table.id); for(auto v:{table.properties.cell_margins.top,table.properties.cell_margins.right,table.properties.cell_margins.bottom,table.properties.cell_margins.left}) e.integer(v);
        }
        e.number(std::count_if(s.stories.begin(),s.stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; }));
        for(const auto& story:s.stories) if(story.kind==StoryKind::table_cell) {
            e.number(story.id); e.number(story.cell_options.wrap_text); e.number(story.cell_options.fit_text); e.number(story.cell_options.inherit_margins);
        }
    }
    if(outline_levels) {
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) { e.number(p->id); e.number(p->style.layout.outline_level); }
        e.number(s.styles.size());
        for(const auto& definition:s.styles) {
            e.number(definition.id); e.number(definition.layout.outline_level.has_value());
            if(definition.layout.outline_level) e.number(*definition.layout.outline_level);
        }
    }
    if(contextual_spacing) {
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) { e.number(p->id); e.number(p->style.layout.contextual_spacing); }
        e.number(s.styles.size());
        for(const auto& definition:s.styles) {
            e.number(definition.id); e.number(definition.layout.contextual_spacing.has_value());
            if(definition.layout.contextual_spacing) e.number(*definition.layout.contextual_spacing);
        }
    }
    if(hyperlinks) {
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) {
            e.number(p->id);e.number(p->hyperlinks.size());
            for(const auto& link:p->hyperlinks) {e.number(link.first);e.number(link.last);e.text(link.target);e.text(link.tooltip);}
        }
    }
    if(numbering) {
        e.number(s.lists.size());
        for(const auto& list:s.lists) {e.number(list.id);e.number(static_cast<unsigned>(list.kind));e.number(list.start);e.text(list.pattern);}
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) {e.number(p->id);e.number(p->list);}
    }
    if(ligatures) {
        e.number(s.paragraphs.size());
        for(const auto& p:s.paragraphs) {
            e.number(p->id);e.number(static_cast<unsigned>(p->style.character.ligatures));e.number(p->characters.size());
            for(const auto& run:p->characters) e.number(static_cast<unsigned>(run.style.ligatures));
        }
        e.number(s.styles.size());
        for(const auto& definition:s.styles) {
            e.number(definition.id);e.number(definition.character.ligatures.has_value());
            if(definition.character.ligatures) e.number(static_cast<unsigned>(*definition.character.ligatures));
        }
    }
    if(inline_notes) {
        e.number(std::count_if(s.objects.begin(),s.objects.end(),[](const auto& object) {return object.inline_reference;}));
        for(const auto& object:s.objects) if(object.inline_reference) e.number(object.id);
    }
    if(note_policy) {
        for(const auto& p:{s.notes.footnotes,s.notes.endnotes}) {e.number(static_cast<unsigned>(p.format));e.number(p.start);e.number(static_cast<unsigned>(p.restart));}
        e.number(static_cast<unsigned>(s.notes.footnote_placement));e.number(static_cast<unsigned>(s.notes.endnote_placement));
    }
    if(note_markers) {
        e.number(std::count_if(s.objects.begin(),s.objects.end(),[](const auto& o) {return o.note_marker.has_value();}));
        for(const auto& o:s.objects) if(o.note_marker) {e.number(o.id);e.marker(*o.note_marker);}
    }
    if(header_images) {
        e.number(s.header);e.number(s.header_distance);e.number(s.objects.size());
        for(const auto& object:s.objects) {e.number(object.id);e.text(object.title);e.text(object.description);}
        auto tabs=[&](const auto& values) {e.number(values.size());for(const auto& tab:values) {e.integer(tab.position);e.number(static_cast<unsigned>(tab.alignment));}};
        e.number(s.paragraphs.size());for(const auto& p:s.paragraphs) {e.number(p->id);tabs(p->style.layout.aligned_tabs);}
        e.number(s.styles.size());for(const auto& style:s.styles) {e.number(style.id);e.number(style.layout.aligned_tabs.has_value());if(style.layout.aligned_tabs) tabs(*style.layout.aligned_tabs);}
    }
    if(review_features) {
        e.number(s.lists.size());for(const auto& list:s.lists) {e.number(list.id);e.number(list.root);e.number(list.level);e.number(list.marker.has_value());if(list.marker) e.marker({*list.marker,false});}
        e.number(s.styles.size());for(const auto& style:s.styles) {
            e.number(style.id);e.number(style.list.has_value());if(style.list) e.number(*style.list);
            for(const auto flag:{style.layout.auto_space_dn,style.layout.baseline_alignment}) {e.number(flag.has_value());if(flag) e.number(*flag);}
        }
        e.number(s.paragraphs.size());for(const auto& p:s.paragraphs) {e.number(p->id);e.number(p->style.layout.auto_space_dn);e.number(p->style.layout.baseline_alignment);}
        e.number(s.first_header);e.number(s.different_first_header);
        e.number(s.objects.size());for(const auto& object:s.objects) {e.number(object.id);e.number(object.geometry.relative_to_page);}
        e.number(s.fields.size());for(const auto& field:s.fields) {e.number(field.id);e.number(field.inline_value);e.text(field.instruction);e.text(field.cached);e.text(field.property);e.number(field.date.has_value());if(field.date) for(const auto& text:{field.date->iso,field.date->format,field.date->language,field.date->calendar,field.date->mapping}) e.text(text);}
        e.number(s.properties.size());for(const auto& [name,text]:s.properties) {e.text(name);e.text(text);}
        std::function<void(const MathNode&)> math=[&](const MathNode& node) {
            e.number(static_cast<unsigned>(node.kind));e.text(node.text);e.number(node.normal);e.number(node.children.size());for(const auto& child:node.children) math(child);
        };
        e.number(std::count_if(s.objects.begin(),s.objects.end(),[](const auto& o) {return bool(o.math);}));
        for(const auto& object:s.objects) if(object.math) {e.number(object.id);math(*object.math);}



    }
    if(book_features) {
        auto section=[&](const std::optional<SectionProperties>& value) {
            e.number(value.has_value());if(!value) return;
            const auto& p=value->page;
            for(auto amount:{p.width,p.height,p.margin_left,p.margin_right,p.margin_top,p.margin_bottom,value->footer_distance}) e.integer(amount);
            e.number(value->footer);e.number(value->first_footer);e.number(value->even_footer);
            e.number(value->different_first_page);e.number(value->even_and_odd);e.number(static_cast<unsigned>(value->start));e.number(value->page_start);
        };
        e.number(s.mirror_margins);section(s.final_section);e.number(s.paragraphs.size());for(const auto& p:s.paragraphs) {e.number(p->id);section(p->section_end);}
        e.number(s.objects.size());for(const auto& o:s.objects) {
            e.number(o.id);const auto& g=o.geometry;for(auto n:{g.rotation,g.inset_left,g.inset_top,g.inset_right,g.inset_bottom,g.wrap_left,g.wrap_top,g.wrap_right,g.wrap_bottom}) e.integer(n);
            e.number(static_cast<unsigned>(g.border.line));e.integer(g.border.width);e.number(g.border.color);e.number(g.background);
        }
    }
    if(report_features) {
        auto control=[&](const std::optional<ContentControl>& value) {
            e.number(value.has_value());if(!value) return;
            e.number(static_cast<unsigned>(value->kind));e.text(value->name);e.text(value->tag);e.integer(value->word_id);e.number(value->items.size());
            for(const auto& item:value->items) {e.text(item.display);e.text(item.value);}
        };
        e.number(s.fields.size());for(const auto& field:s.fields) {e.number(field.id);control(field.control);}
        e.number(s.stories.size());for(const auto& story:s.stories) {e.number(story.id);control(story.control);}
        e.number(s.indexes.size());for(const auto& index:s.indexes) {e.number(index.id);e.number(index.extent);e.text(index.instruction);}
        const auto count=std::count_if(s.paragraphs.begin(),s.paragraphs.end(),[](const auto& p) {return p->section_end.has_value();})+(s.final_section ? 1 : 0);e.number(count);
        auto header=[&](ParagraphId owner,const SectionProperties& section) {e.number(owner);e.number(section.header);e.number(section.first_header);e.number(section.even_header);e.integer(section.header_distance);};
        if(s.final_section) header(0,*s.final_section);for(const auto& p:s.paragraphs) if(p->section_end) header(p->id,*p->section_end);
    }
    if(column_features) {
        auto columns=[&](const TextColumns& value) {e.number(value.count);e.integer(value.gap);e.number(value.separator);};
        columns(s.page.columns);e.number(s.final_section.has_value());if(s.final_section) columns(s.final_section->page.columns);
        e.number(s.paragraphs.size());for(const auto& p:s.paragraphs) {e.number(p->id);e.number(p->section_end.has_value());if(p->section_end) columns(p->section_end->page.columns);}
    }
    if(science_features) {
        e.number(s.font_alternates.size());for(const auto& [family,alternative]:s.font_alternates) {e.text(family);e.text(alternative);}
        e.number(s.objects.size());for(const auto& object:s.objects) {e.number(object.id);e.text(object.external_image);}
        e.number(s.styles.size());for(const auto& style:s.styles) {e.number(style.id);e.number(style.layout.suppress_auto_hyphens.has_value());if(style.layout.suppress_auto_hyphens) e.number(*style.layout.suppress_auto_hyphens);}
        e.number(s.paragraphs.size());for(const auto& p:s.paragraphs) {e.number(p->id);e.number(p->style.layout.suppress_auto_hyphens);}
    }
    if(margin_frames) {
        e.number(s.auto_hyphenation);e.number(s.objects.size());
        for(const auto& object:s.objects) {e.number(object.id);e.number(object.geometry.relative_to_margin);e.number(object.geometry.flip_horizontal);}
    }
    if(large_features) {
        e.number(s.styles.size());for(const auto& style:s.styles) {
            e.number(style.id);for(const auto flag:{style.layout.auto_before,style.layout.auto_after}) {e.number(flag.has_value());if(flag) e.number(*flag);}
            e.number(style.layout.background.has_value());if(style.layout.background) e.number(*style.layout.background);
        }
        e.number(s.paragraphs.size());for(const auto& p:s.paragraphs) {e.number(p->id);e.number(p->style.layout.auto_before);e.number(p->style.layout.auto_after);e.number(p->style.layout.background);}
    }
    if(floating_tables) {
        e.number(s.tables.size());for(const auto& table:s.tables) {
            e.number(table.id);e.number(table.properties.placement.has_value());
            if(table.properties.placement) {const auto& p=*table.properties.placement;for(auto v:{p.x,p.y,p.distance_left,p.distance_top,p.distance_right,p.distance_bottom}) e.integer(v);}
        }
    }
    if (e.bytes.size() > maximum_bytes) throw std::length_error("Checkpoint exceeds 64 MiB");
    return std::move(e.bytes);
}

// Decode into private allocations, then exercise the engine's full import boundary.
// Trailing bytes/version mismatches reject instead of silently losing future fields.
DocumentCheckpoint decode_checkpoint(std::span<const unsigned char> bytes) {
    if (bytes.size() > maximum_bytes) throw std::length_error("Checkpoint exceeds 64 MiB");
    Decoder d{bytes};
    if (d.text() != "TypeliorCheckpoint") throw std::invalid_argument("Unsupported checkpoint format");
    const auto version = d.number();
    if (version < 1 || version > 39) throw std::invalid_argument("Unsupported checkpoint version");
    const auto next_id = d.number();
    auto s = std::make_shared<DocumentState>();
    s->revision = d.number();
    s->page = {d.integer(), d.integer(), d.integer(), d.integer(), d.integer(), d.integer()};
    for (auto count = d.count(); count; --count) {
        auto p = std::make_shared<Paragraph>();
        p->id = d.number(); p->text = d.text();
        auto& style = p->style;
        style.name = d.text(); style.character.family = d.text(); style.character.size = d.integer();
        style.character.bold = d.flag(); style.character.italic = d.flag();
        auto& l = style.layout;
        l.alignment = static_cast<Alignment>(d.kind(3));
        l.space_before = d.integer(); l.space_after = d.integer(); l.left_indent = d.integer(); l.right_indent = d.integer(); l.first_line_indent = d.integer();
        for (auto tabs = d.count(); tabs; --tabs) l.tabs.push_back(d.integer());
        l.page_break_before = d.flag();
        style.character_origin = static_cast<StyleOrigin>(d.kind(2)); style.layout_origin = static_cast<StyleOrigin>(d.kind(2));
        s->paragraphs.push_back(std::move(p));
    }
    for (auto count = d.count(); count; --count) {
        Story story{d.number(), static_cast<StoryKind>(d.kind(version>=33 ? 6 : version>=31 ? 5 : version>=27 ? 4 : 3)), d.number(), {}};
        for (auto blocks = d.count(); blocks; --blocks) story.blocks.push_back({static_cast<BlockKind>(d.kind(1)), d.number()});
        s->stories.push_back(std::move(story));
    }
    for (auto count = d.count(); count; --count) {
        Table t{d.number(), static_cast<std::size_t>(d.number()), static_cast<std::size_t>(d.number()), {}};
        for (auto cells = d.count(); cells; --cells) t.cells.push_back(d.number());
        s->tables.push_back(std::move(t));
    }
    for (auto count = d.count(); count; --count) {
        AnchoredObject o{d.number(), static_cast<AnchoredKind>(d.kind(version>=32 ? 5 : version>=27 ? 3 : 2)), d.number(), d.number()};
        o.geometry = {d.integer(), d.integer(), d.integer(), d.integer(), static_cast<Wrap>(d.kind(1)), d.integer()};
        o.next_frame = d.number(); s->objects.push_back(o);
    }
    for (auto count = d.count(); count; --count) {
        Bookmark b{d.number(), d.text(), {d.anchor(), d.anchor()}};
        s->bookmarks.push_back(std::move(b));
    }
    for (auto count = d.count(); count; --count) {
        Field f{d.number(), static_cast<FieldKind>(d.kind(version>=32 ? 4 : 3)), d.anchor(), d.number()};
        s->fields.push_back(f);
    }
    // Stable registry positions survive replacement of immutable paragraph values.
    // Build once, rather than scanning the complete document for every version tail.
    std::unordered_map<ObjectId,std::size_t> paragraph_positions,story_positions;
    for(std::size_t n=0;n<s->paragraphs.size();++n) if(!paragraph_positions.emplace(s->paragraphs[n]->id,n).second) throw std::invalid_argument("Duplicate checkpoint paragraph identity");
    for(std::size_t n=0;n<s->stories.size();++n) if(!story_positions.emplace(s->stories[n].id,n).second) throw std::invalid_argument("Duplicate checkpoint story identity");
    auto paragraph_owner=[&](ObjectId id) {const auto at=paragraph_positions.find(id);return at==paragraph_positions.end() ? s->paragraphs.end() : s->paragraphs.begin()+at->second;};
    auto story_owner=[&](ObjectId id) {const auto at=story_positions.find(id);return at==story_positions.end() ? s->stories.end() : s->stories.begin()+at->second;};
    if (version >= 2) for (auto count = d.count(); count; --count) {
        const auto id = d.number();
        const auto object = std::find_if(s->objects.begin(), s->objects.end(), [&](const auto& value) { return value.id == id; });
        if (object == s->objects.end() || object->kind != AnchoredKind::image || object->image)
            throw std::invalid_argument("Invalid or duplicate checkpoint image owner");
        if(version>=38) if(const auto resource=d.number()) {
            const auto prior=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& value) {return value.id==resource;});
            if(prior==s->objects.end() || !prior->image || prior==object) throw std::invalid_argument("Invalid checkpoint image resource reference");
            object->image=prior->image;continue;
        }
        const auto width = d.dimension();
        const auto height = d.dimension();
        object->image = std::make_shared<const ImageData>(width, height, d.blob());
    }
    if (version >= 3) for (auto count = d.count(); count; --count) {
        const auto id = d.number();
        const auto owner = paragraph_owner(id);
        if (owner == s->paragraphs.end() || !(*owner)->characters.empty()) throw std::invalid_argument("Invalid or duplicate character-span owner");
        auto p = std::make_shared<Paragraph>(**owner);
        const auto spans = d.count();
        if (!spans) throw std::invalid_argument("Empty character-span record");
        for (auto i = spans; i; --i) {
            const auto first = static_cast<std::size_t>(d.number()), last = static_cast<std::size_t>(d.number());
            CharacterStyle style{d.text(), d.integer(), d.flag(), d.flag()};
            p->characters.push_back({first, last, std::move(style)});
        }
        *owner = std::move(p);
    }
    if (version >= 4) {
        for (auto count = d.count(); count; --count) {
            NamedStyle style; style.id = d.number(); style.key = d.text(); style.name = d.text();
            style.based_on = d.number(); style.next = d.number();
            if (d.flag()) style.character.family = d.text();
            if (d.flag()) style.character.size = d.integer();
            if (d.flag()) style.character.bold = d.flag();
            if (d.flag()) style.character.italic = d.flag();
            if (d.flag()) style.layout.alignment = static_cast<Alignment>(d.kind(3));
            if (d.flag()) style.layout.space_before = d.integer();
            if (d.flag()) style.layout.space_after = d.integer();
            if (d.flag()) style.layout.left_indent = d.integer();
            if (d.flag()) style.layout.right_indent = d.integer();
            if (d.flag()) style.layout.first_line_indent = d.integer();
            if (d.flag()) {
                style.layout.tabs.emplace();
                for (auto tabs = d.count(); tabs; --tabs) style.layout.tabs->push_back(d.integer());
            }
            if (d.flag()) style.layout.page_break_before = d.flag();
            s->styles.push_back(std::move(style));
        }
        if (version == 4 && s->styles.empty()) throw std::invalid_argument("Empty v4 style registry");
        for (auto count = d.count(); count; --count) {
            const auto id = d.number(), definition = d.number();
            const auto owner = paragraph_owner(id);
            if (owner == s->paragraphs.end() || (*owner)->style_definition || !definition) throw std::invalid_argument("Invalid or duplicate style link");
            auto p = std::make_shared<Paragraph>(**owner); p->style_definition = definition;
            if (d.flag()) p->page_break_override = d.flag();
            *owner = std::move(p);
        }
    }
    if (version >= 5) {
        auto color = [&] {
            const auto value = d.number();
            if (value > automatic_color) throw std::invalid_argument("Invalid checkpoint text color");
            return static_cast<std::uint32_t>(value);
        };
        auto appearance = [&](CharacterStyle& c) {
            c.underline = static_cast<TextLine>(d.kind(version >= 6 ? 17 : 2)); c.strike = static_cast<TextLine>(d.kind(2));
            c.color = color(); c.highlight = color(); c.script = static_cast<ScriptPosition>(d.kind(2));
            if (version >= 6) {
                c.underline_color = color(); c.shadow = d.flag(); c.outline = d.flag(); c.emboss = d.flag(); c.engrave = d.flag();
                c.small_caps = d.flag(); c.all_caps = d.flag(); c.hidden = d.flag();
            }
            if(version>=7) {
                c.scale_percent=d.integer(); c.tracking=d.integer(); c.baseline_raise=d.integer();
                c.kerning=static_cast<KerningMode>(d.kind(2)); c.kerning_minimum=d.integer();
            }
        };
        if (d.count() != s->paragraphs.size()) throw std::invalid_argument("Incomplete appearance paragraph set");
        std::unordered_set<ParagraphId> seen;
        for (std::size_t i = 0; i < s->paragraphs.size(); ++i) {
            const auto id = d.number();
            const auto at = paragraph_owner(id);
            if (at == s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate appearance paragraph");
            auto p = std::make_shared<Paragraph>(**at); appearance(p->style.character);
            if (d.count() != p->characters.size()) throw std::invalid_argument("Appearance span count mismatch");
            for (auto& span : p->characters) appearance(span.style);
            *at = std::move(p);
        }
        if (d.count() != s->styles.size()) throw std::invalid_argument("Incomplete appearance style set");
        seen.clear();
        for (std::size_t i = 0; i < s->styles.size(); ++i) {
            const auto id = d.number();
            const auto at = std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& style) { return style.id == id; });
            if (at == s->styles.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate appearance style");
            auto& c = at->character;
            if (d.flag()) c.underline = static_cast<TextLine>(d.kind(version >= 6 ? 17 : 2));
            if (d.flag()) c.strike = static_cast<TextLine>(d.kind(2));
            if (d.flag()) c.color = color();
            if (d.flag()) c.highlight = color();
            if (d.flag()) c.script = static_cast<ScriptPosition>(d.kind(2));
            if (version >= 6) {
                if (d.flag()) c.underline_color = color();
                if (d.flag()) c.shadow = d.flag();
                if (d.flag()) c.outline = d.flag();
                if (d.flag()) c.emboss = d.flag();
                if (d.flag()) c.engrave = d.flag();
                if (d.flag()) c.small_caps = d.flag();
                if (d.flag()) c.all_caps = d.flag();
                if (d.flag()) c.hidden = d.flag();
            }
            if(version>=7) {
                if(d.flag()) c.scale_percent=d.integer();
                if(d.flag()) c.tracking=d.integer();
                if(d.flag()) c.baseline_raise=d.integer();
                if(d.flag()) c.kerning=static_cast<KerningMode>(d.kind(2));
                if(d.flag()) c.kerning_minimum=d.integer();
            }
        }
    }
    if(version>=8) {
        auto spacing=[&] { return LineSpacing{static_cast<LineSpacingRule>(d.kind(2)),d.integer()}; };
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete line-spacing paragraph set");
        std::unordered_set<ParagraphId> seen;
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();
            auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate line-spacing paragraph");
            auto p=std::make_shared<Paragraph>(**at); p->style.layout.line_spacing=spacing(); *at=std::move(p);
        }
        if(d.count()!=s->styles.size()) throw std::invalid_argument("Incomplete line-spacing definition set");
        seen.clear();
        for(std::size_t i=0;i<s->styles.size();++i) {
            const auto id=d.number();
            auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& style) { return style.id==id; });
            if(at==s->styles.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate line-spacing definition");
            if(d.flag()) at->layout.line_spacing=spacing();
        }
    }
    if(version>=9) {
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete pagination paragraph set");
        std::unordered_set<ParagraphId> seen;
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();
            auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate pagination paragraph");
            auto p=std::make_shared<Paragraph>(**at);
            p->style.layout.keep_with_next=d.flag(); p->style.layout.keep_lines=d.flag(); p->style.layout.widow_control=d.flag();
            *at=std::move(p);
        }
        if(d.count()!=s->styles.size()) throw std::invalid_argument("Incomplete pagination definition set");
        seen.clear();
        for(std::size_t i=0;i<s->styles.size();++i) {
            const auto id=d.number();
            auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& style) { return style.id==id; });
            if(at==s->styles.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate pagination definition");
            if(d.flag()) at->layout.keep_with_next=d.flag();
            if(d.flag()) at->layout.keep_lines=d.flag();
            if(d.flag()) at->layout.widow_control=d.flag();
        }
    }
    if(version>=10) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete table width set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t i=0;i<s->tables.size();++i) {
            const auto id=d.number();
            auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& t) { return t.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate table width owner");
            const auto count=d.count();
            if(count && count!=at->columns) throw std::invalid_argument("Table width count differs from columns");
            for(std::size_t c=0;c<count;++c) at->column_widths.push_back(d.integer());
        }
    }
    if(version>=11) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete table properties set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& t) { return t.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate table properties owner");
            at->properties.alignment=static_cast<TableAlignment>(d.kind(2)); at->properties.left_indent=d.integer();
            at->properties.title=d.text(); at->properties.description=d.text();
        }
    }
    if(version>=12) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete table span set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& t) { return t.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate table span owner");
            const auto count=d.count();
            if(count && count!=at->cells.size()) throw std::invalid_argument("Incomplete cell span set");
            for(std::size_t i=0;i<count;++i) at->spans.push_back({d.kind(64),d.kind(64),d.kind(64),d.kind(64)});
        }
    }
    if(version>=13) {
        const auto count=std::count_if(s->stories.begin(),s->stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; });
        if(d.count()!=static_cast<std::size_t>(count)) throw std::invalid_argument("Incomplete cell alignment set");
        std::unordered_set<StoryId> seen;
        for(std::ptrdiff_t i=0;i<count;++i) {
            const auto id=d.number(); auto at=story_owner(id);
            if(at==s->stories.end() || at->kind!=StoryKind::table_cell || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate cell alignment owner");
            at->vertical_alignment=static_cast<CellVerticalAlignment>(d.kind(2));
        }
    }
    if(version>=14) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete row height table set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& table) { return table.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate row height owner");
            const auto count=d.count(); if(count && count!=at->rows) throw std::invalid_argument("Incomplete row height set");
            for(std::size_t r=0;r<count;++r) { const auto rule=static_cast<RowHeightRule>(d.kind(2)); at->row_heights.push_back({rule,d.integer()}); }
        }
    }
    if(version>=15) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete table geometry set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& table) { return table.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate table geometry owner");
            at->properties.relative_width=d.integer(); at->properties.right_to_left=d.kind(1)!=0;
        }
        const auto count=std::count_if(s->stories.begin(),s->stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; });
        if(d.count()!=static_cast<std::size_t>(count)) throw std::invalid_argument("Incomplete cell margin set");
        seen.clear();
        for(std::ptrdiff_t n=0;n<count;++n) {
            const auto id=d.number(); auto at=story_owner(id);
            if(at==s->stories.end() || at->kind!=StoryKind::table_cell || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate cell margin owner");
            at->margins={d.integer(),d.integer(),d.integer(),d.integer()};
            at->cell_options.inherit_margins=at->margins==CellMargins{};
        }
    }
    if(version>=16) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete table appearance set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& table) { return table.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate appearance table");
            auto& p=at->properties; p.style=static_cast<TableStyle>(d.kind(4));
            for(auto* flag:{&p.header_row,&p.total_row,&p.first_column,&p.last_column,&p.banded_rows,&p.banded_columns}) *flag=d.kind(1)!=0;
            const auto count=d.count();
            for(std::size_t e=0;e<count;++e) {
                const bool horizontal=d.kind(1)!=0; const auto row=d.count(),column=d.count(); const auto line=static_cast<BorderLine>(d.kind(4));
                const auto width=d.integer(); const auto color=static_cast<std::uint32_t>(d.kind(automatic_color));
                at->borders.push_back({horizontal,row,column,{line,width,color}});
            }
        }
        const auto count=std::count_if(s->stories.begin(),s->stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; });
        if(d.count()!=static_cast<std::size_t>(count)) throw std::invalid_argument("Incomplete cell shading set");
        seen.clear();
        for(std::ptrdiff_t n=0;n<count;++n) {
            const auto id=d.number(); auto at=story_owner(id);
            if(at==s->stories.end() || at->kind!=StoryKind::table_cell || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate shading cell");
            const auto background=static_cast<std::uint32_t>(d.kind(automatic_color)),foreground=static_cast<std::uint32_t>(d.kind(automatic_color));
            at->shading={background,foreground,static_cast<ShadingPattern>(d.kind(9))};
        }
    }
    if(version>=17) {
        const auto count=std::count_if(s->stories.begin(),s->stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; });
        if(d.count()!=static_cast<std::size_t>(count)) throw std::invalid_argument("Incomplete cell text direction set");
        std::unordered_set<StoryId> seen;
        for(std::ptrdiff_t n=0;n<count;++n) {
            const auto id=d.number(); auto at=story_owner(id);
            if(at==s->stories.end() || at->kind!=StoryKind::table_cell || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate text direction cell");
            at->text_direction=static_cast<CellTextDirection>(d.kind(2));
        }
    }
    if(version>=18) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete header row table set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& table) { return table.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate header row table");
            at->header_rows=d.kind(64);
        }
    }
    if(version>=19) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete keep-together table set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& table) { return table.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate keep-together table");
            at->properties.keep_together=d.flag();
        }
    }
    if(version>=20) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete row split table set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& table) { return table.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate row split table");
            if(d.count()!=at->rows) throw std::invalid_argument("Incomplete row split set");
            std::vector<bool> flags; flags.reserve(at->rows);
            for(std::size_t row=0;row<at->rows;++row) flags.push_back(d.flag());
            // Preserve an absent default height vector for byte-stable v20
            // roundtrips when another table carries the split permission.
            if(!at->row_heights.empty() || std::find(flags.begin(),flags.end(),true)!=flags.end()) {
                at->row_heights.resize(at->rows);
                for(std::size_t row=0;row<at->rows;++row) at->row_heights[row].allow_split=flags[row];
            }
        }
    }
    if(version>=21) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Incomplete default cell margin set");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& t) { return t.id==id; });
            if(at==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate default margin table");
            at->properties.cell_margins={d.integer(),d.integer(),d.integer(),d.integer()};
        }
        const auto count=std::count_if(s->stories.begin(),s->stories.end(),[](const auto& story) { return story.kind==StoryKind::table_cell; });
        if(d.count()!=static_cast<std::size_t>(count)) throw std::invalid_argument("Incomplete cell option set");
        seen.clear();
        for(std::ptrdiff_t n=0;n<count;++n) {
            const auto id=d.number(); auto at=story_owner(id);
            if(at==s->stories.end() || at->kind!=StoryKind::table_cell || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate cell option owner");
            at->cell_options={d.flag(),d.flag(),d.flag()};
        }
    }
    if(version>=22) {
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete paragraph outline set");
        std::unordered_set<ParagraphId> paragraphs;
        for(std::size_t n=0;n<s->paragraphs.size();++n) {
            const auto id=d.number(); auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !paragraphs.insert(id).second) throw std::invalid_argument("Unknown/duplicate outline paragraph");
            auto value=std::make_shared<Paragraph>(**at); value->style.layout.outline_level=d.kind(9); *at=std::move(value);
        }
        if(d.count()!=s->styles.size()) throw std::invalid_argument("Incomplete style outline set");
        std::unordered_set<StyleId> styles;
        for(std::size_t n=0;n<s->styles.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& definition) { return definition.id==id; });
            if(at==s->styles.end() || !styles.insert(id).second) throw std::invalid_argument("Unknown/duplicate outline style");
            if(d.flag()) at->layout.outline_level=d.kind(9);
        }
    }
    if(version>=23) {
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete contextual paragraph set");
        std::unordered_set<ParagraphId> paragraphs;
        for(std::size_t n=0;n<s->paragraphs.size();++n) {
            const auto id=d.number(); auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !paragraphs.insert(id).second) throw std::invalid_argument("Unknown/duplicate contextual paragraph");
            auto value=std::make_shared<Paragraph>(**at); value->style.layout.contextual_spacing=d.flag(); *at=std::move(value);
        }
        if(d.count()!=s->styles.size()) throw std::invalid_argument("Incomplete contextual style set");
        std::unordered_set<StyleId> styles;
        for(std::size_t n=0;n<s->styles.size();++n) {
            const auto id=d.number(); auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& definition) { return definition.id==id; });
            if(at==s->styles.end() || !styles.insert(id).second) throw std::invalid_argument("Unknown/duplicate contextual style");
            if(d.flag()) at->layout.contextual_spacing=d.flag();
        }
    }
    if(version>=24) {
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete hyperlink paragraph set");
        std::unordered_set<ParagraphId> seen;
        for(std::size_t n=0;n<s->paragraphs.size();++n) {
            const auto id=d.number();auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate hyperlink paragraph");
            auto p=std::make_shared<Paragraph>(**at);
            for(auto count=d.count();count;--count) {
                const auto first=d.number(),last=d.number();
                if(first>p->text.size() || last>p->text.size()) throw std::invalid_argument("Recovered hyperlink exceeds text");
                p->hyperlinks.push_back({static_cast<std::size_t>(first),static_cast<std::size_t>(last),d.text(),d.text()});
            }
            validate_hyperlink_spans(*p);*at=std::move(p);
        }
    }
    if(version>=25) {
        for(auto count=d.count();count;--count) {
            const auto id=d.number();const auto kind=static_cast<ListKind>(d.kind(1));const auto start=d.number();
            if(!start || start>1000000000) throw std::invalid_argument("Invalid recovered list start");
            s->lists.push_back({id,kind,static_cast<std::uint32_t>(start),d.text()});
        }
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete numbered paragraph set");
        std::unordered_set<ParagraphId> seen;
        for(std::size_t n=0;n<s->paragraphs.size();++n) {
            const auto id=d.number();const auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate numbered paragraph");
            auto p=std::make_shared<Paragraph>(**at);p->list=d.number();*at=std::move(p);
        }
    }
    if(version>=26) {
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Incomplete ligature paragraph set");
        std::unordered_set<ParagraphId> seen;
        for(std::size_t n=0;n<s->paragraphs.size();++n) {
            const auto id=d.number();auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Unknown/duplicate ligature paragraph");
            auto p=std::make_shared<Paragraph>(**at);p->style.character.ligatures=static_cast<LigatureMode>(d.kind(16));
            if(d.count()!=p->characters.size()) throw std::invalid_argument("Incomplete ligature character set");
            for(auto& run:p->characters) run.style.ligatures=static_cast<LigatureMode>(d.kind(16));
            *at=std::move(p);
        }
        if(d.count()!=s->styles.size()) throw std::invalid_argument("Incomplete ligature style set");
        std::unordered_set<StyleId> styles;
        for(std::size_t n=0;n<s->styles.size();++n) {
            const auto id=d.number();auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& definition) {return definition.id==id;});
            if(at==s->styles.end() || !styles.insert(id).second) throw std::invalid_argument("Unknown/duplicate ligature style");
            if(d.flag()) at->character.ligatures=static_cast<LigatureMode>(d.kind(16));
        }
    }
    if(version>=28) {
        std::unordered_set<ObjectId> seen;
        for(auto count=d.count();count;--count) {
            const auto id=d.number();
            const auto object=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(object==s->objects.end() || !seen.insert(id).second ||
                (object->kind!=AnchoredKind::footnote && object->kind!=AnchoredKind::endnote && !(version>=31 && object->kind==AnchoredKind::image) && !(version>=32 && object->kind==AnchoredKind::math)))
                throw std::invalid_argument("Unknown/duplicate/non-note inline reference");
            object->inline_reference=true;
        }
    }
    if(version>=29) {
        for(auto* p:{&s->notes.footnotes,&s->notes.endnotes}) {
            p->format=static_cast<NoteNumberFormat>(d.kind(2));
            const auto start=d.number();if(!start || start>65535) throw std::invalid_argument("Invalid recovered note start");
            p->start=static_cast<std::uint32_t>(start);p->restart=static_cast<NoteRestart>(d.kind(2));
        }
        s->notes.footnote_placement=static_cast<FootnotePlacement>(d.kind(1));s->notes.endnote_placement=static_cast<EndnotePlacement>(d.kind(1));
    }
    if(version>=30) {
        std::unordered_set<ObjectId> seen;
        for(auto count=d.count();count;--count) {
            const auto id=d.number();auto at=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(at==s->objects.end() || !at->inline_reference || !seen.insert(id).second) throw std::invalid_argument("Invalid recovered note marker owner");
            at->note_marker=d.marker();
        }
    }
    if(version>=31) {
        s->header=d.number();s->header_distance=d.integer();std::unordered_set<ObjectId> seen;
        if(d.count()!=s->objects.size()) throw std::invalid_argument("Image metadata count mismatch");
        for(std::size_t i=0;i<s->objects.size();++i) {
            const auto id=d.number();auto at=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(at==s->objects.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid image metadata owner");
            at->title=d.text();at->description=d.text();
        }
        auto tabs=[&] {std::vector<AlignedTab> result;for(auto count=d.count();count;--count) result.push_back({d.integer(),static_cast<TabAlignment>(d.kind(1))});return result;};
        seen.clear();if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Aligned tab paragraph count mismatch");
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid aligned tab paragraph");
            auto p=std::make_shared<Paragraph>(**at);p->style.layout.aligned_tabs=tabs();*at=p;
        }
        seen.clear();if(d.count()!=s->styles.size()) throw std::invalid_argument("Aligned tab style count mismatch");
        for(std::size_t i=0;i<s->styles.size();++i) {
            const auto id=d.number();auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& style) {return style.id==id;});
            if(at==s->styles.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid aligned tab style");
            if(d.flag()) at->layout.aligned_tabs=tabs();
        }
    }
    if(version>=32) {
        std::unordered_set<ObjectId> seen;if(d.count()!=s->lists.size()) throw std::invalid_argument("List family count mismatch");
        for(std::size_t i=0;i<s->lists.size();++i) {
            const auto id=d.number();auto at=std::find_if(s->lists.begin(),s->lists.end(),[&](const auto& value) {return value.id==id;});
            if(at==s->lists.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid list family owner");at->root=d.number();at->level=static_cast<std::uint8_t>(d.kind(8));
            if(d.flag()) {const auto marker=d.marker();if(marker.gap) throw std::invalid_argument("Invalid list marker record");at->marker=marker.style;}
        }
        seen.clear();if(d.count()!=s->styles.size()) throw std::invalid_argument("Style list binding count mismatch");
        for(std::size_t i=0;i<s->styles.size();++i) {
            const auto id=d.number();auto at=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& value) {return value.id==id;});
            if(at==s->styles.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid numbered style owner");
            if(d.flag()) at->list=d.number();if(d.flag()) at->layout.auto_space_dn=d.flag();if(d.flag()) at->layout.baseline_alignment=d.flag();
        }
        seen.clear();if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Paragraph policy count mismatch");
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();auto at=paragraph_owner(id);
            if(at==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid paragraph policy owner");
            auto value=std::make_shared<Paragraph>(**at);value->style.layout.auto_space_dn=d.flag();value->style.layout.baseline_alignment=d.flag();*at=value;
        }
        s->first_header=d.number();s->different_first_header=d.flag();seen.clear();if(d.count()!=s->objects.size()) throw std::invalid_argument("Frame origin count mismatch");
        for(std::size_t i=0;i<s->objects.size();++i) {
            const auto id=d.number();auto at=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& value) {return value.id==id;});
            if(at==s->objects.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid frame origin owner");at->geometry.relative_to_page=d.flag();
        }
        seen.clear();if(d.count()!=s->fields.size()) throw std::invalid_argument("Inline field count mismatch");
        for(std::size_t i=0;i<s->fields.size();++i) {
            const auto id=d.number();auto at=std::find_if(s->fields.begin(),s->fields.end(),[&](const auto& value) {return value.id==id;});
            if(at==s->fields.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid inline field owner");at->inline_value=d.flag();at->instruction=d.text();at->cached=d.text();at->property=d.text();if(d.flag()) at->date=DateControl{d.text(),d.text(),d.text(),d.text(),d.text()};
        }
        const auto property_count=d.count();for(std::size_t i=0;i<property_count;++i) {
            auto name=d.text();auto value=d.text();if(!s->properties.emplace(std::move(name),std::move(value)).second) throw std::invalid_argument("Duplicate recovered property");
        }
        std::size_t node_count=0;std::function<MathNode(unsigned)> math=[&](unsigned depth) {
            if(++node_count>512 || depth>16) throw std::invalid_argument("Recovered mathematics exceeds bounded profile");
            MathNode node;node.kind=static_cast<MathKind>(d.kind(version>=36 ? 10 : 4));node.text=d.text();node.normal=d.flag();const auto count=d.count();
            if(count>512) throw std::invalid_argument("Too many mathematical operands");for(std::size_t i=0;i<count;++i) node.children.push_back(math(depth+1));return node;
        };
        const auto equations=d.count();seen.clear();if(equations>s->objects.size()) throw std::invalid_argument("Too many recovered equations");
        for(std::size_t i=0;i<equations;++i) {
            const auto id=d.number();auto at=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(at==s->objects.end() || at->kind!=AnchoredKind::math || !seen.insert(id).second) throw std::invalid_argument("Invalid recovered math owner");
            node_count=0;auto node=math(0);validate_math(node);at->math=std::make_shared<const MathNode>(std::move(node));
        }



    }
    if(version>=33) {
        auto section=[&]() -> std::optional<SectionProperties> {
            if(!d.flag()) return {};SectionProperties value;auto& p=value.page;
            p.width=d.integer();p.height=d.integer();p.margin_left=d.integer();p.margin_right=d.integer();p.margin_top=d.integer();p.margin_bottom=d.integer();value.footer_distance=d.integer();
            value.footer=d.number();value.first_footer=d.number();value.even_footer=d.number();
            value.different_first_page=d.flag();value.even_and_odd=d.flag();value.start=static_cast<SectionProperties::Start>(d.kind(3));value.page_start=static_cast<std::uint32_t>(d.kind(1000000000));
            return value;
        };
        s->mirror_margins=d.flag();s->final_section=section();std::unordered_set<ParagraphId> seen;if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Section paragraph count mismatch");
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();auto found=paragraph_owner(id);
            if(found==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid recovered section owner");
            auto copy=std::make_shared<Paragraph>(**found);copy->section_end=section();*found=std::move(copy);
        }
        seen.clear();if(d.count()!=s->objects.size()) throw std::invalid_argument("Frame appearance count mismatch");
        for(std::size_t i=0;i<s->objects.size();++i) {
            const auto id=d.number();auto found=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(found==s->objects.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid frame appearance owner");
            auto& g=found->geometry;g.rotation=d.integer();g.inset_left=d.integer();g.inset_top=d.integer();g.inset_right=d.integer();g.inset_bottom=d.integer();g.wrap_left=d.integer();g.wrap_top=d.integer();g.wrap_right=d.integer();g.wrap_bottom=d.integer();
            g.border.line=static_cast<BorderLine>(d.kind(1));g.border.width=d.integer();g.border.color=static_cast<std::uint32_t>(d.kind(automatic_color));g.background=static_cast<std::uint32_t>(d.kind(automatic_color));
        }
    }
    if(version>=34) {
        auto control=[&]() -> std::optional<ContentControl> {
            if(!d.flag()) return {};ContentControl value;value.kind=static_cast<ControlKind>(d.kind(2));value.name=d.text();value.tag=d.text();value.word_id=d.integer();
            const auto count=d.count();if(count>256) throw std::invalid_argument("Recovered control has too many choices");
            for(std::size_t i=0;i<count;++i) value.items.push_back({d.text(),d.text()});validate_content_control(value);return value;
        };
        std::unordered_set<ObjectId> seen;if(d.count()!=s->fields.size()) throw std::invalid_argument("Control field count mismatch");
        for(std::size_t i=0;i<s->fields.size();++i) {
            const auto id=d.number();auto found=std::find_if(s->fields.begin(),s->fields.end(),[&](const auto& f) {return f.id==id;});
            if(found==s->fields.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid control field owner");found->control=control();
        }
        seen.clear();if(d.count()!=s->stories.size()) throw std::invalid_argument("Control story count mismatch");
        for(std::size_t i=0;i<s->stories.size();++i) {
            const auto id=d.number();auto found=story_owner(id);
            if(found==s->stories.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid control story owner");found->control=control();
        }
        const auto count=d.count();for(std::size_t i=0;i<count;++i) s->indexes.push_back({d.number(),d.number(),d.text()});
        const auto section_count=static_cast<std::size_t>(std::count_if(s->paragraphs.begin(),s->paragraphs.end(),[](const auto& p) {return p->section_end.has_value();}))+(s->final_section ? 1 : 0);
        if(d.count()!=section_count) throw std::invalid_argument("Section header count mismatch");seen.clear();
        for(std::size_t i=0;i<section_count;++i) {
            const auto id=d.number();if(!seen.insert(id).second) throw std::invalid_argument("Duplicate section header owner");
            SectionProperties* section=nullptr;std::shared_ptr<Paragraph> copy;
            if(!id) {if(s->final_section) section=&*s->final_section;}
            else {
                auto found=paragraph_owner(id);
                if(found!=s->paragraphs.end() && (*found)->section_end) {copy=std::make_shared<Paragraph>(**found);section=&*copy->section_end;*found=copy;}
            }
            if(!section) throw std::invalid_argument("Missing section header owner");
            section->header=d.number();section->first_header=d.number();section->even_header=d.number();section->header_distance=d.integer();
        }
    }
    if(version>=35) {
        auto columns=[&]() {TextColumns value;value.count=static_cast<std::uint8_t>(d.kind(12));value.gap=d.integer();value.separator=d.flag();return value;};
        s->page.columns=columns();if(d.flag()!=s->final_section.has_value()) throw std::invalid_argument("Column section-tail mismatch");
        if(s->final_section) s->final_section->page.columns=columns();
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Column paragraph count mismatch");std::unordered_set<ParagraphId> seen;
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();auto found=paragraph_owner(id);
            if(found==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid column paragraph owner");
            if(d.flag()!=(*found)->section_end.has_value()) throw std::invalid_argument("Column section ownership mismatch");
            if((*found)->section_end) {auto copy=std::make_shared<Paragraph>(**found);copy->section_end->page.columns=columns();*found=std::move(copy);}
        }
    }
    if(version>=36) {
        const auto alternatives=d.count();if(alternatives>1024) throw std::invalid_argument("Too many recovered font alternatives");
        for(std::size_t i=0;i<alternatives;++i) {
            const auto family=d.text(),alternative=d.text();
            if(!s->font_alternates.emplace(family,alternative).second) throw std::invalid_argument("Duplicate recovered font alternative");
        }
        if(d.count()!=s->objects.size()) throw std::invalid_argument("Linked-image owner count mismatch");std::unordered_set<ObjectId> seen;
        for(std::size_t i=0;i<s->objects.size();++i) {
            const auto id=d.number();auto found=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(found==s->objects.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid linked-image owner");found->external_image=d.text();
        }
        seen.clear();if(d.count()!=s->styles.size()) throw std::invalid_argument("Hyphenation style count mismatch");
        for(std::size_t i=0;i<s->styles.size();++i) {
            const auto id=d.number();auto found=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& style) {return style.id==id;});
            if(found==s->styles.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid hyphenation style owner");if(d.flag()) found->layout.suppress_auto_hyphens=d.flag();
        }
        seen.clear();if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Hyphenation paragraph count mismatch");
        for(std::size_t i=0;i<s->paragraphs.size();++i) {
            const auto id=d.number();auto found=paragraph_owner(id);
            if(found==s->paragraphs.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid hyphenation paragraph owner");
            auto copy=std::make_shared<Paragraph>(**found);copy->style.layout.suppress_auto_hyphens=d.flag();*found=std::move(copy);
        }
    }
    if(version>=37) {
        s->auto_hyphenation=d.flag();if(d.count()!=s->objects.size()) throw std::invalid_argument("Margin-frame owner count mismatch");std::unordered_set<ObjectId> seen;
        for(std::size_t i=0;i<s->objects.size();++i) {
            const auto id=d.number();auto found=std::find_if(s->objects.begin(),s->objects.end(),[&](const auto& o) {return o.id==id;});
            if(found==s->objects.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid margin-frame owner");
            found->geometry.relative_to_margin=d.flag();found->geometry.flip_horizontal=d.flag();
        }
    }
    if(version>=38) {
        if(d.count()!=s->styles.size()) throw std::invalid_argument("Paragraph appearance style count mismatch");std::unordered_set<StyleId> styles;
        for(std::size_t n=0;n<s->styles.size();++n) {
            const auto id=d.number();auto found=std::find_if(s->styles.begin(),s->styles.end(),[&](const auto& style) {return style.id==id;});
            if(found==s->styles.end() || !styles.insert(id).second) throw std::invalid_argument("Invalid paragraph appearance style owner");
            if(d.flag()) found->layout.auto_before=d.flag();if(d.flag()) found->layout.auto_after=d.flag();if(d.flag()) found->layout.background=d.kind(automatic_color);
        }
        if(d.count()!=s->paragraphs.size()) throw std::invalid_argument("Paragraph appearance count mismatch");std::unordered_set<ParagraphId> paragraphs;
        for(std::size_t n=0;n<s->paragraphs.size();++n) {
            const auto id=d.number();auto found=paragraph_owner(id);
            if(found==s->paragraphs.end() || !paragraphs.insert(id).second) throw std::invalid_argument("Invalid paragraph appearance owner");
            auto copy=std::make_shared<Paragraph>(**found);copy->style.layout.auto_before=d.flag();copy->style.layout.auto_after=d.flag();copy->style.layout.background=d.kind(automatic_color);*found=std::move(copy);
        }
    }
    if(version>=39) {
        if(d.count()!=s->tables.size()) throw std::invalid_argument("Floating table owner count mismatch");
        std::unordered_set<ObjectId> seen;
        for(std::size_t n=0;n<s->tables.size();++n) {
            const auto id=d.number();auto found=std::find_if(s->tables.begin(),s->tables.end(),[&](const auto& t) {return t.id==id;});
            if(found==s->tables.end() || !seen.insert(id).second) throw std::invalid_argument("Invalid floating table owner");
            if(d.flag()) {TablePlacement p;Twips* values[]{&p.x,&p.y,&p.distance_left,&p.distance_top,&p.distance_right,&p.distance_bottom};for(auto* v:values) *v=d.integer();found->properties.placement=p;}
        }
    }
    if (d.offset != bytes.size()) throw std::invalid_argument("Trailing checkpoint data");
    Document validated({s, next_id});
    return validated.checkpoint();
}

std::string checkpoint_checksum(std::span<const unsigned char> bytes) {
    std::uint64_t value = 14695981039346656037ULL;
    for (auto byte : bytes) { value ^= byte; value *= 1099511628211ULL; }
    std::ostringstream result; result << std::hex << std::setfill('0') << std::setw(16) << value;
    return result.str();
}
} // namespace typelior
