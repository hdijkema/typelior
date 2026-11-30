// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_dialog.h"
#include "formatting.h"
#include "presentation.h"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>
#include <algorithm>
#include <array>

namespace typelior {
using namespace turjan;
namespace {
// add/replace preserves literal user names, rather than interpreting menu paths.
void option(Fl_Choice& choice, const std::string& name) { const auto index = choice.add(" "); choice.replace(index, name.c_str()); }
struct Form {
    Presentation& presentation;
    Snapshot state;
    std::vector<NamedStyle> entries;
    NamedStyle draft;
    Fl_Double_Window window{690, 590};
    Fl_Choice *list, *base, *next, *font, *bold, *italic, *alignment, *page_break;
    Fl_Input *name, *size, *tabs;
    std::array<Fl_Input*, 5> geometry{};
    Fl_Box* preview;
    Fl_Button* remove;
    int action = 0;
    std::array<std::pair<Form*, int>, 5> actions{};
    std::size_t buttons = 0;
    Form(const Snapshot& snapshot, StyleId selected, Presentation& text, bool dark);
    void load(const NamedStyle& style);
    NamedStyle read() const;
    void refresh_preview();
};
// All draft controls are parent-owned and labels are copied/translated on creation.
Form::Form(const Snapshot& snapshot, StyleId selected, Presentation& text, bool dark)
    : presentation(text), state(snapshot), entries(snapshot->styles) {
    for (auto preset : paragraph_presets) {
        auto value = preset_definition(preset);
        if (std::none_of(entries.begin(), entries.end(), [&](const auto& entry) { return entry.key == value.key; })) entries.push_back(value);
    }
    window.copy_label(presentation.tr("Manage styles").c_str());
    auto choice = [&](int x, int y, int width, const char* label) {
        auto* field = new Fl_Choice(x, y, width, 28); field->copy_label(presentation.tr(label).c_str()); return field;
    };
    auto input = [&](int x, int y, int width, const char* label) {
        auto* field = new Fl_Input(x, y, width, 28); field->copy_label(presentation.tr(label).c_str()); return field;
    };
    list = choice(155, 20, 510, "Style");
    for (const auto& entry : entries) option(*list, entry.name);
    name = input(155, 60, 510, "Name");
    base = choice(155, 100, 510, "Based on"); option(*base, presentation.tr("Document defaults"));
    next = choice(155, 140, 510, "Next paragraph"); option(*next, presentation.tr("Same style"));
    for (const auto& entry : state->styles) { option(*base, entry.name); option(*next, entry.name); }
    auto* kind = new Fl_Box(155, 176, 510, 24); kind->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    kind->copy_label(presentation.tr("Paragraph style; empty properties inherit from the base.").c_str());
    font = choice(155, 210, 305, "Font"); option(*font, presentation.tr("Inherit"));
    for (auto family : document_font_families) option(*font, family);
    size = input(565, 210, 100, "Size (pt)");
    bold = choice(155, 250, 150, "Bold"); italic = choice(405, 250, 150, "Italic");
    for (auto* field : {bold, italic}) { option(*field, presentation.tr("Inherit")); option(*field, presentation.tr("Off")); option(*field, presentation.tr("On")); }
    alignment = choice(155, 290, 150, "Alignment");
    for (auto value : {"Inherit", "Left", "Center", "Right", "Justified"}) option(*alignment, presentation.tr(value));
    const char* labels[]{"Before (pt)", "After (pt)", "Left (pt)", "Right (pt)", "First line (pt)"};
    for (std::size_t i = 0; i < geometry.size(); ++i) {
        const int row = static_cast<int>(i / 2), column = static_cast<int>(i % 2);
        geometry[i] = input(column ? 565 : 155, 330 + row * 38, 100, labels[i]);
    }
    tabs = input(405, 406, 260, "Tabs (pt)"); tabs->tooltip("Left tabs separated by semicolons; empty inherits; none clears");
    page_break = choice(475, 290, 190, "Page break before");
    for (auto value : {"Inherit", "Off", "On"}) option(*page_break, presentation.tr(value));
    preview = new Fl_Box(25, 452, 640, 65); preview->box(FL_BORDER_BOX); preview->labelsize(18);
    auto button = [&](int x, int width, const char* label, int command) {
        auto* item = new Fl_Button(x, 540, width, 30); item->copy_label(presentation.tr(label).c_str());
        auto& binding = actions.at(buttons++); binding = {this, command};
        item->callback([](Fl_Widget*, void* context) { auto& binding = *static_cast<std::pair<Form*, int>*>(context); binding.first->action = binding.second; }, &binding);
        return item;
    };
    auto* create = button(25, 90, "New", 0);
    create->callback([](Fl_Widget*, void* context) {
        auto& form = *static_cast<Form*>(context);
        NamedStyle draft; draft.name = "New style"; draft.based_on = form.draft.id;
        form.list->value(-1); form.load(draft);
    }, this);
    remove = button(125, 90, "Delete", 3);
    button(305, 90, "Save", 1); button(405, 145, "Save and apply", 2);
    auto* cancel = button(560, 105, "Cancel", 4); cancel->shortcut(FL_Escape);
    list->callback([](Fl_Widget*, void* context) {
        auto& form = *static_cast<Form*>(context);
        if (form.list->value() >= 0) form.load(form.entries.at(static_cast<std::size_t>(form.list->value())));
    }, this);
    for (auto* field : {static_cast<Fl_Widget*>(name), static_cast<Fl_Widget*>(size), static_cast<Fl_Widget*>(tabs),
        static_cast<Fl_Widget*>(font), static_cast<Fl_Widget*>(base), static_cast<Fl_Widget*>(next), static_cast<Fl_Widget*>(bold),
        static_cast<Fl_Widget*>(italic), static_cast<Fl_Widget*>(alignment), static_cast<Fl_Widget*>(page_break)}) {
        field->when(FL_WHEN_CHANGED); field->callback([](Fl_Widget*, void* context) { static_cast<Form*>(context)->refresh_preview(); }, this);
    }
    for (auto* field : geometry) { field->when(FL_WHEN_CHANGED); field->callback([](Fl_Widget*, void* context) { static_cast<Form*>(context)->refresh_preview(); }, this); }
    window.callback([](Fl_Widget*, void* context) { static_cast<Form*>(context)->action = 4; }, this);
    window.end(); window.set_modal(); presentation.apply(window, dark);
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) { return entry.id == selected && selected; });
    const auto index = found == entries.end() ? 0 : static_cast<int>(found - entries.begin());
    list->value(index); load(entries[index]);
}

// Blank fields and tri-state choices retain inheritance, including explicit false.
void Form::load(const NamedStyle& style) {
    draft = style; name->value(style.name.c_str());
    auto select = [&](Fl_Choice* field, StyleId id) {
        int index = 0;
        for (std::size_t i = 0; i < state->styles.size(); ++i) if (state->styles[i].id == id) index = static_cast<int>(i) + 1;
        field->value(index);
    };
    select(base, style.based_on); select(next, style.next);
    font->value(0);
    if (style.character.family) {
        font->value(-1);
        for (int i = 0; i < 3; ++i) if (*style.character.family == document_font_families[i]) font->value(i + 1);
    }
    size->value(point_text(style.character.size).c_str());
    bold->value(style.character.bold ? (*style.character.bold ? 2 : 1) : 0);
    italic->value(style.character.italic ? (*style.character.italic ? 2 : 1) : 0);
    alignment->value(style.layout.alignment ? static_cast<int>(*style.layout.alignment) + 1 : 0);
    page_break->value(style.layout.page_break_before ? (*style.layout.page_break_before ? 2 : 1) : 0);
    const std::array<std::optional<Twips>, 5> values{style.layout.space_before, style.layout.space_after,
        style.layout.left_indent, style.layout.right_indent, style.layout.first_line_indent};
    for (std::size_t i = 0; i < values.size(); ++i) geometry[i]->value(point_text(values[i]).c_str());
    std::string stops;
    if (style.layout.tabs) {
        stops = "none";
        if (!style.layout.tabs->empty()) { stops.clear(); for (auto value : *style.layout.tabs) { if (!stops.empty()) stops += "; "; stops += point_text(value); } }
    }
    tabs->value(stops.c_str());
    if (style.id) remove->activate(); else remove->deactivate();
    refresh_preview();
}

// Parse only a private definition. Canonical graph validation remains in the engine.
NamedStyle Form::read() const {
    auto value = draft; value.name = name->value();
    auto id = [&](const Fl_Choice* field) { return field->value() <= 0 ? StyleId{} : state->styles.at(static_cast<std::size_t>(field->value() - 1)).id; };
    value.based_on = id(base); value.next = id(next);
    if (font->value() == 0) value.character.family.reset();
    else if (font->value() > 0) value.character.family = document_font_families[font->value() - 1];
    value.character.size = parse_points(size->value());
    if (value.character.size && (*value.character.size < 20 || *value.character.size > 4000)) throw std::invalid_argument("Font size must be 1 to 200 points");
    auto flag = [](Fl_Choice* field) -> std::optional<bool> { if (!field->value()) return {}; return field->value() == 2; };
    value.character.bold = flag(bold); value.character.italic = flag(italic); value.layout.page_break_before = flag(page_break);
    value.layout.alignment.reset(); if (alignment->value()) value.layout.alignment = static_cast<Alignment>(alignment->value() - 1);
    value.layout.space_before = parse_points(geometry[0]->value()); value.layout.space_after = parse_points(geometry[1]->value());
    value.layout.left_indent = parse_points(geometry[2]->value()); value.layout.right_indent = parse_points(geometry[3]->value());
    value.layout.first_line_indent = parse_points(geometry[4]->value());
    value.layout.tabs.reset();
    const std::string text = tabs->value();
    if (!text.empty()) {
        value.layout.tabs.emplace();
        if (text != "none") {
            std::size_t first = 0;
            for (;;) {
                const auto end = text.find(';', first);
                const auto stop = parse_points(std::string_view(text).substr(first, end == std::string::npos ? end : end - first));
                if (!stop) throw std::invalid_argument("Enter semicolon-separated tab positions or none");
                value.layout.tabs->push_back(*stop);
                if (end == std::string::npos) break;
                first = end + 1;
            }
        }
    }
    return value;
}

// Native glyph preview is illustrative; document layout/PDF use the exact font engine.
void Form::refresh_preview() {
    try {
        auto value = read();
        auto state_copy = *state;
        if (!value.id) value.id = UINT64_MAX;
        std::erase_if(state_copy.styles, [&](const auto& entry) { return entry.id == value.id; });
        state_copy.styles.push_back(value);
        const auto resolved = resolve_named_style(state_copy, value.id);
        const auto& character = resolved.character;
        Fl_Font face = character.family == "Liberation Serif" ? FL_TIMES : character.family == "Liberation Mono" ? FL_COURIER : FL_HELVETICA;
        if (character.bold) face += 1;
        if (character.italic) face += 2;
        preview->labelfont(face); preview->labelsize(std::clamp(static_cast<int>(character.size / 20), 8, 30));
        preview->copy_label(presentation.tr("The quick brown fox. AaBbCc 123").c_str());
    } catch (const std::exception&) { preview->labelfont(FL_HELVETICA); preview->labelsize(14); preview->copy_label(presentation.tr("Check style properties").c_str()); }
    preview->redraw();
}
}

// One result leaves the dialog; save/remove do not mutate a live document here.
std::optional<StyleChange> edit_styles(const Snapshot& state, StyleId selected, Presentation& presentation, bool dark) {
    Form form(state, selected, presentation, dark); form.window.show();
    for (;;) {
        while (!form.action) Fl::wait();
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
            std::erase_if(check.styles, [&](const auto& entry) { return entry.id == value.id; });
            check.styles.push_back(value);
            (void)resolve_named_style(check, value.id);
            value.id = form.draft.id;
            return StyleChange{form.action == 2 ? StyleAction::apply : StyleAction::save, std::move(value)};
        } catch (const std::exception& error) { fl_alert("%s", presentation.tr(error.what()).c_str()); form.action = 0; }
    }
}
} // namespace typelior
