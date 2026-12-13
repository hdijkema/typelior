// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_dialog.h"
#include "style_properties.h"
#include "style_preview.h"
#include "font_chooser.h"
#include <fltk_fontchooser/font_chooser.h>
#include "ribbon_icons.h"
#include <fltk_toolbar_svg.h>
#include <fltk_tristate_check_button.h>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Multiline_Output.H>
#include "formatting.h"
#include "presentation.h"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>
#include <algorithm>
#include <array>

namespace typelior {
using namespace turjan;
namespace {
// add/replace preserves literal user names, rather than interpreting menu paths.
void option(Fl_Choice& choice, const std::string& name) { const auto index = choice.add(" "); choice.replace(index, name.c_str()); }
using Check = Fl_Tristate_Check_Button;
struct Form {
    Presentation& presentation;
    Snapshot state;
    std::vector<NamedStyle> entries;
    NamedStyle draft;
    bool dark;
    Fl_Double_Window window{740, 630};
    Fl_Choice *list, *base, *next;
    Fl_Font_Chooser* font;
    Fl_Input *name, *before, *after;
    Fl_Input_Choice* size;
    Check *bold, *italic;
    Fl_Check_Button* apply;
    Fl_Box* preview;
    std::unique_ptr<StylePreview> rendering;
    Fl_Multiline_Output* description;
    Fl_Button *remove, *base_alignment;
    std::vector<Fl_Box*> headings;
    std::array<fltk_toolbar::SvgButton*, 4> alignments{};
    int action = 0;
    std::array<std::pair<Form*, int>, 12> actions{};
    std::size_t buttons = 0;
    Form(const Snapshot& snapshot, StyleId selected, Presentation& text, bool dark_mode, std::string_view selected_key);
    void load(const NamedStyle& style);
    NamedStyle read() const;
    void refresh_preview();
    void sync_formatting();
    void change(int operation);
    void properties(StylePropertyPage page);
    void create_style();
};
// Metadata, direct formatting and contextual output compose one private draft.
Form::Form(const Snapshot& snapshot, StyleId selected, Presentation& text, bool dark_mode, std::string_view selected_key)
    : presentation(text), state(snapshot), entries(snapshot->styles), dark(dark_mode) {
    for (auto preset : paragraph_presets) {
        auto value = preset_definition(preset);
        if (std::none_of(entries.begin(), entries.end(), [&](const auto& entry) { return entry.key == value.key; })) entries.push_back(value);
    }
    window.copy_label(presentation.tr("Modify style").c_str());
    auto heading = [&](int y, const char* text) {
        auto* label = new Fl_Box(14, y, 710, 18); label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        label->copy_label(presentation.tr(text).c_str()); headings.push_back(label);
    };
    auto choice = [&](int y, const char* label) {
        auto* field = new Fl_Choice(144, y, 580, 24); field->copy_label(presentation.tr(label).c_str()); return field;
    };
    heading(10, "Properties");
    list = choice(34, "Style"); for (const auto& entry : entries) option(*list, presentation.style_caption(entry.key,entry.name));
    name = new Fl_Input(144, 62, 580, 24); name->copy_label(presentation.tr("Name").c_str());
    auto* kind = choice(90, "Style type"); option(*kind, presentation.tr("Paragraph")); kind->value(0); kind->deactivate();
    base = choice(118, "Based on"); option(*base, presentation.tr("Document defaults"));
    next = choice(146, "Next paragraph"); option(*next, presentation.tr("Same style"));
    for (const auto& entry : state->styles) { option(*base, presentation.style_caption(entry.key,entry.name)); option(*next, presentation.style_caption(entry.key,entry.name)); }
    heading(180, "Formatting");
    font = new Fl_Font_Chooser(16, 204, 244, 26);
    configure_font_chooser(*font,presentation,true);
    font->copy_tooltip(presentation.tr("Font family").c_str());
    size = new Fl_Input_Choice(268, 204, 66, 26); size->copy_tooltip(presentation.tr("Size (pt)").c_str());
    configure_font_sizes(*size);
    bold = new Check(342, 204, 62, 26); bold->copy_label(presentation.tr("Bold").c_str());
    italic = new Check(414, 204, 66, 26); italic->copy_label(presentation.tr("Italic").c_str());
    for (auto* check : {bold, italic}) check->copy_tooltip(presentation.tr("Gray dash inherits; click or Space cycles inherit, on, off.").c_str());
    auto* reset_font = new Fl_Button(494, 204, 110, 26); reset_font->copy_label(presentation.tr("Base font").c_str());
    reset_font->callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->change(7); }, this);
    auto* font_more = new Fl_Button(612, 204, 112, 26); font_more->copy_label(presentation.tr("Font...").c_str());
    font_more->callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::font); }, this);
    const char* labels[]{"Align left", "Align center", "Align right", "Justify"};
    const char* artwork[]{icons::align_left, icons::align_center, icons::align_right, icons::align_justify};
    for (int i = 0; i < 4; ++i) {
        auto* item = new fltk_toolbar::SvgButton(16 + i * 30, 240, 26, 26);
        item->type(FL_TOGGLE_BUTTON); item->copy_tooltip(presentation.tr(labels[i]).c_str()); item->svg(icons::themed(artwork[i], dark), 20);
        auto& binding = actions.at(buttons++); binding = {this, i};
        item->callback([](Fl_Widget*, void* p) { auto& binding = *static_cast<std::pair<Form*, int>*>(p); binding.first->change(binding.second); }, &binding);
        alignments[i] = item;
    }
    base_alignment = new Fl_Button(142, 240, 54, 26); base_alignment->copy_label(presentation.tr("Base").c_str()); base_alignment->type(FL_TOGGLE_BUTTON);
    base_alignment->copy_tooltip(presentation.tr("Inherit paragraph alignment").c_str());
    base_alignment->callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->change(4); }, this);
    before = new Fl_Input(262, 240, 52, 26); before->copy_label(presentation.tr("Before").c_str());
    after = new Fl_Input(374, 240, 52, 26); after->copy_label(presentation.tr("After").c_str());
    for (auto* field : {before, after}) field->copy_tooltip(presentation.tr("Paragraph spacing in points; empty inherits.").c_str());
    for (int i = 0; i < 2; ++i) {
        auto* item = new fltk_toolbar::SvgButton(448 + i * 30, 240, 26, 26); item->svg(icons::themed(i ? icons::indent_more : icons::indent_less, dark), 20);
        item->copy_tooltip(presentation.tr(i ? "Increase indent" : "Decrease indent").c_str());
        auto& binding = actions.at(buttons++); binding = {this, 5 + i};
        item->callback([](Fl_Widget*, void* p) { auto& binding = *static_cast<std::pair<Form*, int>*>(p); binding.first->change(binding.second); }, &binding);
    }
    auto* paragraph_more = new Fl_Button(524, 240, 200, 26); paragraph_more->copy_label(presentation.tr("Paragraph...").c_str());
    paragraph_more->callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::paragraph); }, this);
    auto* hint = new Fl_Box(16, 274, 708, 22); hint->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE); hint->copy_label(presentation.tr("Gray dash and empty values inherit from the base style. Spacing is in points.").c_str());
    auto* paper = new Fl_Box(16, 302, 708, 174); paper->box(FL_BORDER_BOX);
    preview = new Fl_Box(24, 308, 692, 162); preview->box(FL_FLAT_BOX);
    rendering = std::make_unique<StylePreview>(*preview, true);
    description = new Fl_Multiline_Output(16, 484, 708, 68);
    apply = new Fl_Check_Button(16, 560, 480, 26); apply->copy_label(presentation.tr("Apply style to the selected paragraphs").c_str());
    auto* scope = new Fl_Box(520, 560, 204, 26); scope->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE); scope->copy_label(presentation.tr("This document only").c_str());
    auto* format = new Fl_Menu_Button(16, 594, 96, 26); format->copy_label(presentation.tr("Format").c_str());
    format->add(presentation.tr("Font...").c_str(), 0, [](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::font); }, this);
    format->add(presentation.tr("Paragraph...").c_str(), 0, [](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::paragraph); }, this);
    format->add(presentation.tr("Tabs...").c_str(), 0, [](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::tabs); }, this);
    for (auto* label : {"Borders and shading...", "Language...", "Frame...", "Numbering...", "Shortcut..."}) format->add(presentation.tr(label).c_str(), 0, nullptr, nullptr, FL_MENU_INACTIVE);
    auto button = [&](int x, int width, const char* label, int command) {
        auto* item = new Fl_Button(x, 594, width, 26); item->copy_label(presentation.tr(label).c_str());
        auto& binding = actions.at(buttons++); binding = {this, command};
        item->callback([](Fl_Widget*, void* p) { auto& binding = *static_cast<std::pair<Form*, int>*>(p); binding.first->action = binding.second; }, &binding);
        return item;
    };
    auto* create = button(128, 70, "New", 0);
    create->callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->create_style(); },this);
    remove = button(208, 70, "Delete", 3);
    button(522, 90, "OK", 1);
    auto* cancel = button(624, 100, "Cancel", 4); cancel->shortcut(FL_Escape);
    list->callback([](Fl_Widget*, void* p) { auto& form = *static_cast<Form*>(p); if (form.list->value() >= 0) form.load(form.entries.at(static_cast<std::size_t>(form.list->value()))); }, this);
    for (auto* field : {static_cast<Fl_Widget*>(name), static_cast<Fl_Widget*>(base), static_cast<Fl_Widget*>(next), static_cast<Fl_Widget*>(font), static_cast<Fl_Widget*>(size), static_cast<Fl_Widget*>(before), static_cast<Fl_Widget*>(after), static_cast<Fl_Widget*>(bold), static_cast<Fl_Widget*>(italic)}) {
        field->when(static_cast<unsigned char>(dynamic_cast<Fl_Button*>(field) ? FL_WHEN_RELEASE : FL_WHEN_CHANGED));
        field->callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->refresh_preview(); }, this);
    }
    window.callback([](Fl_Widget*, void* p) { static_cast<Form*>(p)->action = 4; }, this);
    window.end(); window.set_modal(); presentation.apply(window, dark);
    paper->color(FL_WHITE); preview->color(FL_WHITE);
    for (auto* label : headings) label->labelfont(FL_HELVETICA_BOLD);
    const auto selected_color = dark ? fl_rgb_color(71,116,168) : fl_rgb_color(214,230,249);
    for (auto* item : alignments) item->selection_color(selected_color);
    base_alignment->selection_color(selected_color);
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) { return selected_key.empty() ? entry.id == selected && selected : entry.key == selected_key; });
    const auto index = found == entries.end() ? 0 : static_cast<int>(found - entries.begin()); list->value(index); load(entries[index]);
}

// New definitions derive from the selected registered style and get a unique name;
// opening the workflow leaves the live document and ID frontier untouched.
void Form::create_style() {
    NamedStyle value; value.name = "New style"; value.based_on = draft.id;
    for (int suffix = 2; std::any_of(entries.begin(),entries.end(),[&](const auto& entry) { return entry.name == value.name; }); ++suffix)
        value.name = "New style "+std::to_string(suffix);
    list->value(-1); load(value);
}

// A fresh definition resets metadata/apply state; child OK only synchronizes formatting.
void Form::load(const NamedStyle& style) {
    draft = style; name->value(style.name.c_str());
    auto select = [&](Fl_Choice* field, StyleId id) { int index = 0; for (std::size_t i = 0; i < state->styles.size(); ++i) if (state->styles[i].id == id) index = static_cast<int>(i) + 1; field->value(index); };
    select(base, style.based_on); select(next, style.next); apply->value(!style.id);
    if (style.id) remove->activate(); else remove->deactivate(); sync_formatting(); refresh_preview();
}

// Absence remains visible as inherit/blank/gray, never flattened to effective false.
void Form::sync_formatting() {
    font->value(0);
    if (draft.character.family) { font->value(-1); for (std::size_t i = 0; i < font_families().size(); ++i) if (*draft.character.family == font_families()[i]) font->value(static_cast<int>(i) + 1); }
    size->value(point_text(draft.character.size).c_str()); before->value(point_text(draft.layout.space_before).c_str()); after->value(point_text(draft.layout.space_after).c_str());
    bold->state(draft.character.bold ? (*draft.character.bold ? Check::State::on : Check::State::off) : Check::State::mixed);
    italic->state(draft.character.italic ? (*draft.character.italic ? Check::State::on : Check::State::off) : Check::State::mixed);
}

// Direct controls and nested editors replace the same private property values.
void Form::change(int operation) {
    try {
        auto value = read();
        if (operation < 4) value.layout.alignment = static_cast<Alignment>(operation);
        else if (operation == 4) value.layout.alignment.reset();
        else if (operation == 7) value.character = {};
        else {
            const auto current = style_draft_values(state, value).layout.left_indent;
            value.layout.left_indent = static_cast<Twips>(std::clamp<std::int64_t>(std::int64_t(current) + (operation == 5 ? -240 : 240), std::min<Twips>(0,current), std::max<Twips>(14400,current)));
        }
        draft = std::move(value); sync_formatting(); refresh_preview();
    } catch (const std::exception& error) { fl_alert("%s", presentation.tr(error.what()).c_str()); }
}

void Form::properties(StylePropertyPage page) {
    try { auto value = read(); if (edit_style_properties(page, value, state, presentation, dark)) { draft = std::move(value); sync_formatting(); } refresh_preview(); }
    catch (const std::exception& error) { fl_alert("%s", presentation.tr(error.what()).c_str()); }
}

// Parse only a private definition. Canonical graph validation remains in the engine.
NamedStyle Form::read() const {
    auto value = draft; value.name = name->value();
    auto id = [&](const Fl_Choice* field) { return field->value() <= 0 ? StyleId{} : state->styles.at(static_cast<std::size_t>(field->value() - 1)).id; };
    value.based_on = id(base); value.next = id(next);
    if (!font->value()) value.character.family.reset();
    else if (font->value() > 0) value.character.family = font_families().at(static_cast<std::size_t>(font->value() - 1));
    value.character.size = parse_points(size->value());
    if (value.character.size && (*value.character.size < 20 || *value.character.size > 4000)) throw std::invalid_argument("Font size must be 1 to 200 points");
    value.character.bold = bold->state() == Check::State::mixed ? std::optional<bool>{} : bold->state() == Check::State::on;
    value.character.italic = italic->state() == Check::State::mixed ? std::optional<bool>{} : italic->state() == Check::State::on;
    value.layout.space_before = parse_points(before->value()); value.layout.space_after = parse_points(after->value());
    return value;
}

// Canonical synthetic context and a readable definition summary update together.
void Form::refresh_preview() {
    try {
        const auto value = read(); const auto resolved = style_draft_values(state, value);
        rendering->update(resolved);
        for (int i = 0; i < 4; ++i) alignments[i]->value(resolved.layout.alignment == static_cast<Alignment>(i));
        base_alignment->value(!value.layout.alignment);
        const char* labels[]{"Left", "Center", "Right", "Justified"};
        auto summary = resolved.character.family + ", " + point_text(resolved.character.size) + " pt";
        if (resolved.character.bold) summary += ", " + presentation.tr("Bold");
        if (resolved.character.italic) summary += ", " + presentation.tr("Italic");
        summary += " | " + presentation.tr(labels[static_cast<int>(resolved.layout.alignment)]);
        summary += "\n" + presentation.tr("Before") + ": " + point_text(resolved.layout.space_before) + " pt; " + presentation.tr("After") + ": " + point_text(resolved.layout.space_after) + " pt; " + presentation.tr("Left indent") + ": " + point_text(resolved.layout.left_indent) + " pt";
        auto caption=[&](StyleId id) { const auto& entry=find_named_style(*state,id); return presentation.style_caption(entry.key,entry.name); };
        summary += "\n" + presentation.tr("Based on") + ": " + (value.based_on ? caption(value.based_on) : presentation.tr("Document defaults"));
        summary += "; " + presentation.tr("Next paragraph") + ": " + (value.next ? caption(value.next) : presentation.tr("Same style"));
        description->value(summary.c_str());
    } catch (const std::exception& error) { preview->image(nullptr); preview->copy_label(presentation.tr(error.what()).c_str()); }
    preview->redraw();
}

}

// One result leaves the dialog; save/remove do not mutate a live document here.
std::optional<StyleChange> edit_styles(const Snapshot& state, StyleId selected, Presentation& presentation, bool dark, std::string_view selected_key, bool create) {
    Form form(state, selected, presentation, dark, selected_key);
    if (create) form.create_style();
    form.window.show();
    for (;;) {
        while (!form.action) Fl::wait(.05);
        if (form.action == 4) return {};
        try {
            if (form.action == 3) {
                for (const auto& entry : state->styles) if (entry.id != form.draft.id && (entry.based_on == form.draft.id || entry.next == form.draft.id))
                    throw std::invalid_argument("Reassign styles based on or following this style before deletion");
                return StyleChange{StyleAction::remove, form.draft};
            }
            auto value = form.read();
            if (value.name.find_first_not_of(' ') == std::string::npos || value.name.find_first_of("\n\t") != std::string::npos)
                throw std::invalid_argument("Style name must be nonempty single-line text");
            for (const auto& entry : form.entries) if ((entry.id != value.id || entry.key != value.key) && entry.name == value.name)
                throw std::invalid_argument("A style with this name already exists");
            // Definition resolution validates dimensions/base chains before returning.
            auto check = *state;
            if (!value.id) value.id = UINT64_MAX;
            std::erase_if(check.styles.write(), [&](const auto& entry) { return entry.id == value.id; });
            check.styles.push_back(value);
            form.rendering->update(resolve_named_style(check, value.id));
            value.id = form.draft.id;
            return StyleChange{form.apply->value() ? StyleAction::apply : StyleAction::save, std::move(value)};
        } catch (const std::exception& error) { fl_alert("%s", presentation.tr(error.what()).c_str()); form.action = 0; }
    }
}
} // namespace typelior
