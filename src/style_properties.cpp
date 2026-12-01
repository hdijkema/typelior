// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_properties.h"
#include "style_preview.h"
#include "font_chooser.h"
#include <fltk_fontchooser/font_chooser.h>
#include <fltk_colorchooser/color_chooser.h>
#include "formatting.h"
#include "presentation.h"
#include <fltk_tristate_check_button.h>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>
#include <algorithm>
#include <array>
#include <charconv>
#include <iomanip>
#include <sstream>
#include <functional>

namespace typelior {
using namespace turjan;
// Temporary identity is confined to this owned preview copy, never persisted.
ParagraphStyle style_draft_values(const Snapshot& state, const NamedStyle& draft) {
    auto copy = *state;
    auto value = draft;
    if (!value.id) value.id = UINT64_MAX;
    std::erase_if(copy.styles, [&](const auto& entry) { return entry.id == value.id; });
    copy.styles.push_back(value);
    return resolve_named_style(copy, value.id);
}
namespace {
using Check = Fl_Tristate_Check_Button;
// Native parent owns all child widgets; callback context remains on this modal stack.
struct Dialog {
    Fl_Double_Window window;
    int action = 0;
    Dialog(int width, int height, const char* title, Presentation& text) : window(width, height) {
        window.copy_label(text.tr(title).c_str());
        auto* ok = new Fl_Return_Button(width - 215, height - 46, 90, 28); ok->copy_label(text.tr("OK").c_str());
        auto* cancel = new Fl_Button(width - 115, height - 46, 90, 28); cancel->copy_label(text.tr("Cancel").c_str()); cancel->shortcut(FL_Escape);
        ok->callback([](Fl_Widget*, void* p) { static_cast<Dialog*>(p)->action = 1; }, this);
        cancel->callback([](Fl_Widget*, void* p) { static_cast<Dialog*>(p)->action = 2; }, this);
        window.callback([](Fl_Widget*, void* p) { static_cast<Dialog*>(p)->action = 2; }, this);
    }
    void show(Presentation& text, bool dark) { window.end(); window.set_modal(); text.apply(window, dark); window.show(); }
    bool accepted() { while (!action) Fl::wait(.05); return action == 1; }
    void error(const std::exception& error, Presentation& text) { fl_alert("%s", text.tr(error.what()).c_str()); action = 0; }
};
void option(Fl_Choice& field, const std::string& value) { const auto index = field.add(" "); field.replace(index, value.c_str()); }
Fl_Input* input(int x, int y, int width, const char* caption, Presentation& text) {
    auto* field = new Fl_Input(x, y, width, 28); field->copy_label(text.tr(caption).c_str()); return field;
}
Fl_Choice* choice(int x, int y, int width, const char* caption, Presentation& text) {
    auto* field = new Fl_Choice(x, y, width, 28); field->copy_label(text.tr(caption).c_str()); return field;
}
Check* boolean(int x, int y, int width, const char* caption, std::optional<bool> value, Presentation& text) {
    auto* field = new Check(x, y, width, 28); field->copy_label(text.tr(caption).c_str());
    field->state(value ? (*value ? Check::State::on : Check::State::off) : Check::State::mixed);
    field->copy_tooltip(text.tr("Click or Space: inherit, on, off. A gray dash means inherit from the base style.").c_str());
    return field;
}
std::optional<bool> optional(const Check& field) {
    if (field.state() == Check::State::mixed) return {};
    return field.state() == Check::State::on;
}
// Callback-owned function objects live until their modal window has closed.
void on_change(Fl_Widget& widget, std::function<void()>& action) {
    widget.when(static_cast<unsigned char>(dynamic_cast<Fl_Button*>(&widget) ? FL_WHEN_RELEASE : FL_WHEN_CHANGED)); widget.callback([](Fl_Widget*, void* p) { (*static_cast<std::function<void()>*>(p))(); }, &action);
}
// Empty colors inherit/keep; auto is an explicit automatic ink/no-highlight value.
std::string color_text(std::optional<std::uint32_t> value) {
    if (!value) return {};
    if (*value == automatic_color) return "auto";
    std::ostringstream out; out << '#' << std::hex << std::setfill('0') << std::setw(6) << *value; return out.str();
}
std::optional<std::uint32_t> color_value(std::string_view text) {
    if (text.empty()) return {};
    if (text == "auto") return automatic_color;
    if (text.size() != 7 || text.front() != '#') throw std::invalid_argument("Color must be #RRGGBB, auto or empty");
    std::uint32_t value = 0;
    const auto parsed = std::from_chars(text.data()+1,text.data()+text.size(),value,16);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data()+text.size()) throw std::invalid_argument("Invalid RGB color");
    return value;
}

// Ordinary native boxes provide a labeled separator; no new widget type is needed.
void section(int y,const char* title,Presentation& text) {
    auto* caption = new Fl_Box(28,y-7,90,20); caption->copy_label(text.tr(title).c_str());
    caption->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    auto* rule = new Fl_Box(126,y+3,386,1); rule->box(FL_DOWN_FRAME);
}

// Font changes are private until OK; inherited booleans retain their gray state.
bool font_dialog(NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark, bool selection) {
    Dialog form(540,516,selection ? "Font" : "Style font",text);
    section(18,"Typeface",text);
    auto* font = new Fl_Font_Chooser(130,42,380,28); font->copy_label(text.tr("Font").c_str());
    configure_font_chooser(*font,text,true);
    if (selection) { auto choices = font->fonts(); choices[0] = text.tr("Keep existing"); font->fonts(std::move(choices)); }
    font->value(0);
    if (draft.character.family) {
        font->value(-1);
        for (std::size_t i = 0; i < font_families().size(); ++i) if (*draft.character.family == font_families()[i]) font->value(static_cast<int>(i) + 1);
    }
    auto* size = new Fl_Input_Choice(130,84,90,28); size->copy_label(text.tr("Size (pt)").c_str());
    configure_font_sizes(*size); size->value(point_text(draft.character.size).c_str());
    auto* bold = boolean(250,84,110,"Bold",draft.character.bold,text);
    auto* italic = boolean(380,84,130,"Italic",draft.character.italic,text);
    section(130,"Effects",text);
    auto* underline = choice(130,154,130,"Underline",text);
    auto* strike = choice(370,154,140,"Strikethrough",text);
    for (auto* field : {underline,strike}) for (auto* label : {selection ? "Keep existing" : "Inherit","None","Single","Double"}) option(*field,text.tr(label));
    underline->value(draft.character.underline ? static_cast<int>(*draft.character.underline)+1 : 0);
    strike->value(draft.character.strike ? static_cast<int>(*draft.character.strike)+1 : 0);
    auto* script = choice(130,196,380,"Position",text);
    for (auto* label : {selection ? "Keep existing" : "Inherit","Normal","Superscript","Subscript"}) option(*script,text.tr(label));
    script->value(draft.character.script ? static_cast<int>(*draft.character.script)+1 : 0);
    section(244,"Colors",text);
    auto* color = input(130,268,100,"Text color",text); color->value(color_text(draft.character.color).c_str());
    auto* highlight = input(370,268,104,"Highlight",text); highlight->value(color_text(draft.character.highlight).c_str());
    auto* ink_picker = new fltk_colorchooser::Button(236,268,24,28);
    auto* highlight_picker = new fltk_colorchooser::Button(480,268,30,28);
    highlight_picker->kind(fltk_colorchooser::Kind::highlight);
    for (auto* picker : {ink_picker,highlight_picker}) picker->translator([&text](std::string_view id) { return text.tr(id); });
    for (auto* field : {color,highlight}) field->copy_tooltip(text.tr("#RRGGBB, auto, or empty to inherit/keep existing").c_str());
    auto* legend = new Fl_Box(28,306,484,28); legend->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    legend->copy_label(text.tr(selection ? "Gray dash / empty: keep existing formatting." : "Gray dash / empty: inherit from base style.").c_str());
    if (selection) for (auto* field : {bold,italic}) field->copy_tooltip(text.tr("Gray dash keeps existing selected values; on/off explicitly changes them.").c_str());
    section(346,"Preview",text);
    auto* preview = new Fl_Box(28,364,484,90); preview->box(FL_FLAT_BOX);
    StylePreview rendering(*preview, false);
    auto read = [&] {
        auto value = draft;
        if (!font->value()) value.character.family.reset();
        else if (font->value() > 0) value.character.family = font_families().at(static_cast<std::size_t>(font->value() - 1));
        value.character.size = parse_points(size->value());
        if (value.character.size && (*value.character.size < 20 || *value.character.size > 4000)) throw std::invalid_argument("Font size must be 1 to 200 points");
        value.character.bold = optional(*bold); value.character.italic = optional(*italic);
        value.character.underline = underline->value() ? std::optional{static_cast<TextLine>(underline->value()-1)} : std::nullopt;
        value.character.strike = strike->value() ? std::optional{static_cast<TextLine>(strike->value()-1)} : std::nullopt;
        value.character.script = script->value() ? std::optional{static_cast<ScriptPosition>(script->value()-1)} : std::nullopt;
        value.character.color = color_value(color->value()); value.character.highlight = color_value(highlight->value());
        return value;
    };
    std::function<void()> update = [&] {
        try {
            const auto value = read();
            ink_picker->selected_color(value.character.color.value_or(automatic_color));
            highlight_picker->selected_color(value.character.highlight.value_or(automatic_color));
            const auto resolved = style_draft_values(state,value);
            highlight_picker->contrast_color(resolved.character.color == automatic_color ? 0 : resolved.character.color);
            rendering.update(resolved);
        }
        catch (const std::exception& error) { preview->image(nullptr); preview->copy_label(text.tr(error.what()).c_str()); }
    };
    Fl_Widget* fields[]{font,size,bold,italic,underline,strike,script,color,highlight};
    for (auto* field : fields) on_change(*field,update);
    std::function<void()> pick_ink = [&] { color->value(color_text(ink_picker->selected_color()).c_str()); update(); };
    std::function<void()> pick_highlight = [&] { highlight->value(color_text(highlight_picker->selected_color()).c_str()); update(); };
    on_change(*ink_picker,pick_ink); on_change(*highlight_picker,pick_highlight);
    form.show(text, dark); preview->color(FL_WHITE); font->take_focus(); update();
    while (form.accepted()) {
        try { const auto value = read(); rendering.update(style_draft_values(state, value)); draft.character = value.character; return true; }
        catch (const std::exception& error) { form.error(error, text); }
    }
    return false;
}

// Paragraph values inherit individually; page-break has the same three-state meaning.
bool paragraph_dialog(NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark) {
    Dialog form(580, 390, "Style paragraph", text);
    auto* alignment = choice(160, 30, 240, "Alignment", text);
    for (auto label : {"Inherit", "Left", "Center", "Right", "Justified"}) option(*alignment, text.tr(label));
    alignment->value(draft.layout.alignment ? static_cast<int>(*draft.layout.alignment) + 1 : 0);
    const char* labels[]{"Before (pt)", "After (pt)", "Left (pt)", "Right (pt)", "First line (pt)"};
    const std::array<std::optional<Twips>, 5> values{draft.layout.space_before, draft.layout.space_after, draft.layout.left_indent, draft.layout.right_indent, draft.layout.first_line_indent};
    std::array<Fl_Input*, 5> geometry{};
    for (std::size_t i = 0; i < geometry.size(); ++i) {
        geometry[i] = input(i % 2 ? 440 : 160, 88 + static_cast<int>(i / 2) * 42, 110, labels[i], text);
        geometry[i]->value(point_text(values[i]).c_str());
    }
    auto* page_break = boolean(28, 226, 520, "Page break before", draft.layout.page_break_before, text);
    auto* note = new Fl_Box(28, 268, 520, 48); note->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    note->copy_label(text.tr("Empty fields and a gray dash inherit from the base style.").c_str());
    form.show(text, dark); alignment->take_focus();
    while (form.accepted()) {
        try {
            auto value = draft;
            value.layout.alignment.reset(); if (alignment->value()) value.layout.alignment = static_cast<Alignment>(alignment->value() - 1);
            value.layout.space_before = parse_points(geometry[0]->value()); value.layout.space_after = parse_points(geometry[1]->value());
            value.layout.left_indent = parse_points(geometry[2]->value()); value.layout.right_indent = parse_points(geometry[3]->value());
            value.layout.first_line_indent = parse_points(geometry[4]->value()); value.layout.page_break_before = optional(*page_break);
            (void)style_draft_values(state, value); draft.layout = value.layout; return true;
        } catch (const std::exception& error) { form.error(error, text); }
    }
    return false;
}

// Left tab stops have explicit set/delete/clear actions; inheritance is separate
// from an explicitly empty list. All mutations stay inside this nested draft.
bool tabs_dialog(NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark) {
    Dialog form(450, 385, "Style tabs", text);
    auto inherited = draft; inherited.layout.tabs.reset();
    const auto base = style_draft_values(state, inherited).layout.tabs;
    auto values = draft.layout.tabs.value_or(base);
    auto* inherit = new Fl_Check_Button(24, 20, 400, 28); inherit->copy_label(text.tr("Use tabs from base style").c_str()); inherit->value(!draft.layout.tabs);
    auto* position = input(150, 68, 125, "Position (pt)", text);
    auto* stops = new Fl_Hold_Browser(24, 112, 250, 170);
    auto* set = new Fl_Button(294, 112, 130, 28); set->copy_label(text.tr("Set").c_str());
    auto* remove = new Fl_Button(294, 154, 130, 28); remove->copy_label(text.tr("Delete").c_str());
    auto* clear = new Fl_Button(294, 196, 130, 28); clear->copy_label(text.tr("Clear all").c_str());
    auto* label = new Fl_Box(24, 292, 400, 28); label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE); label->copy_label(text.tr("Left-aligned tab stops").c_str());
    std::function<void()> refresh = [&] {
        stops->clear();
        for (auto value : inherit->value() ? base : values) stops->add(point_text(value).c_str());
        for (auto* field : {static_cast<Fl_Widget*>(position), static_cast<Fl_Widget*>(stops), static_cast<Fl_Widget*>(set), static_cast<Fl_Widget*>(remove), static_cast<Fl_Widget*>(clear)}) {
            if (inherit->value()) field->deactivate(); else field->activate();
        }
    };
    std::function<void()> select = [&] { if (stops->value() > 0) position->value(point_text(values.at(static_cast<std::size_t>(stops->value() - 1))).c_str()); };
    std::function<void()> add = [&] {
        try {
            const auto value = parse_points(position->value());
            if (!value || *value <= 0) throw std::invalid_argument("Enter a positive tab position in points");
            auto at = std::lower_bound(values.begin(), values.end(), *value);
            if (at == values.end() || *at != *value) values.insert(at, *value);
            refresh();
        } catch (const std::exception& error) { fl_alert("%s", text.tr(error.what()).c_str()); }
    };
    std::function<void()> erase = [&] { if (stops->value() > 0) values.erase(values.begin() + stops->value() - 1); refresh(); };
    std::function<void()> erase_all = [&] { values.clear(); refresh(); };
    on_change(*inherit, refresh); on_change(*stops, select); on_change(*set, add); on_change(*remove, erase); on_change(*clear, erase_all);
    form.show(text, dark); refresh(); inherit->take_focus();
    while (form.accepted()) {
        try {
            auto value = draft;
            if (inherit->value()) value.layout.tabs.reset(); else value.layout.tabs = values;
            (void)style_draft_values(state, value); draft.layout.tabs = value.layout.tabs; return true;
        } catch (const std::exception& error) { form.error(error, text); }
    }
    return false;
}
}

bool edit_style_properties(StylePropertyPage page, NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark, bool selection) {
    switch (page) {
    case StylePropertyPage::font: return font_dialog(draft, state, text, dark,selection);
    case StylePropertyPage::paragraph: return paragraph_dialog(draft, state, text, dark);
    case StylePropertyPage::tabs: return tabs_dialog(draft, state, text, dark);
    }
    throw std::invalid_argument("Unknown style property page");
}
} // namespace typelior
