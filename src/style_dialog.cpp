// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_dialog.h"
#include "style_properties.h"
#include "formatting.h"
#include "presentation.h"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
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
struct Form {
    Presentation& presentation;
    Snapshot state;
    std::vector<NamedStyle> entries;
    NamedStyle draft;
    bool dark;
    Fl_Double_Window window{650, 520};
    Fl_Choice *list, *base, *next;
    Fl_Input* name;
    Fl_Box *preview, *font_summary, *paragraph_summary;
    Fl_Button* remove;
    std::vector<Fl_Box*> headings;
    int action = 0;
    std::array<std::pair<Form*, int>, 5> actions{};
    std::size_t buttons = 0;
    Form(const Snapshot& snapshot, StyleId selected, Presentation& text, bool dark_mode);
    void load(const NamedStyle& style);
    NamedStyle read() const;
    void refresh_preview();
    void properties(StylePropertyPage page);
};
// Metadata and previews stay in the main window; Format owns focused property editors.
Form::Form(const Snapshot& snapshot, StyleId selected, Presentation& text, bool dark_mode)
    : presentation(text), state(snapshot), entries(snapshot->styles), dark(dark_mode) {
    for (auto preset : paragraph_presets) {
        auto value = preset_definition(preset);
        if (std::none_of(entries.begin(), entries.end(), [&](const auto& entry) { return entry.key == value.key; })) entries.push_back(value);
    }
    window.copy_label(presentation.tr("Manage styles").c_str());
    auto heading = [&](int y, const char* text) {
        auto* label = new Fl_Box(20, y, 610, 22); label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        label->labelfont(FL_HELVETICA_BOLD); label->copy_label(presentation.tr(text).c_str()); headings.push_back(label);
    };
    auto choice = [&](int y, const char* label) {
        auto* field = new Fl_Choice(160, y, 465, 28); field->copy_label(presentation.tr(label).c_str()); return field;
    };
    heading(12, "Properties");
    list = choice(42, "Style"); for (const auto& entry : entries) option(*list, entry.name);
    name = new Fl_Input(160, 80, 465, 28); name->copy_label(presentation.tr("Name").c_str());
    base = choice(118, "Based on"); option(*base, presentation.tr("Document defaults"));
    next = choice(156, "Next paragraph"); option(*next, presentation.tr("Same style"));
    for (const auto& entry : state->styles) { option(*base, entry.name); option(*next, entry.name); }
    auto* kind = new Fl_Box(160, 194, 465, 22); kind->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE); kind->copy_label(presentation.tr("Paragraph style").c_str());
    heading(230, "Formatting");
    font_summary = new Fl_Box(24, 260, 600, 26); font_summary->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    paragraph_summary = new Fl_Box(24, 290, 600, 34); paragraph_summary->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    auto* paper = new Fl_Box(24, 336, 602, 90); paper->box(FL_BORDER_BOX);
    preview = new Fl_Box(36, 344, 578, 74); preview->box(FL_FLAT_BOX); preview->align(FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    auto* note = new Fl_Box(24, 432, 602, 24); note->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE); note->copy_label(presentation.tr("Stored in this document").c_str());
    auto* format = new Fl_Menu_Button(20, 472, 105, 28); format->copy_label(presentation.tr("Format").c_str());
    format->add(presentation.tr("Font...").c_str(), 0, [](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::font); }, this);
    format->add(presentation.tr("Paragraph...").c_str(), 0, [](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::paragraph); }, this);
    format->add(presentation.tr("Tabs...").c_str(), 0, [](Fl_Widget*, void* p) { static_cast<Form*>(p)->properties(StylePropertyPage::tabs); }, this);
    for (const auto* label : {"Borders and shading...", "Language...", "Frame...", "Numbering...", "Shortcut..."}) format->add(presentation.tr(label).c_str(), 0, nullptr, nullptr, FL_MENU_INACTIVE);
    auto button = [&](int x, int width, const char* label, int command) {
        auto* item = new Fl_Button(x, 472, width, 28); item->copy_label(presentation.tr(label).c_str());
        auto& binding = actions.at(buttons++); binding = {this, command};
        item->callback([](Fl_Widget*, void* context) { auto& binding = *static_cast<std::pair<Form*, int>*>(context); binding.first->action = binding.second; }, &binding);
        return item;
    };
    auto* create = button(140, 70, "New", 0);
    create->callback([](Fl_Widget*, void* context) {
        auto& form = *static_cast<Form*>(context); NamedStyle draft; draft.name = "New style"; draft.based_on = form.draft.id;
        form.list->value(-1); form.load(draft);
    }, this);
    remove = button(220, 70, "Delete", 3);
    button(320, 70, "Save", 1); button(400, 130, "Save and apply", 2);
    auto* cancel = button(540, 90, "Cancel", 4); cancel->shortcut(FL_Escape);
    list->callback([](Fl_Widget*, void* context) {
        auto& form = *static_cast<Form*>(context);
        if (form.list->value() >= 0) form.load(form.entries.at(static_cast<std::size_t>(form.list->value())));
    }, this);
    for (auto* field : {static_cast<Fl_Widget*>(name), static_cast<Fl_Widget*>(base), static_cast<Fl_Widget*>(next)}) {
        field->when(FL_WHEN_CHANGED); field->callback([](Fl_Widget*, void* context) { static_cast<Form*>(context)->refresh_preview(); }, this);
    }
    window.callback([](Fl_Widget*, void* context) { static_cast<Form*>(context)->action = 4; }, this);
    window.end(); window.set_modal(); presentation.apply(window, dark);
    paper->color(FL_WHITE); preview->color(FL_WHITE); preview->labelcolor(FL_BLACK);
    for (auto* label : headings) label->labelfont(FL_HELVETICA_BOLD);
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) { return entry.id == selected && selected; });
    const auto index = found == entries.end() ? 0 : static_cast<int>(found - entries.begin());
    list->value(index); load(entries[index]);
}

// Loading another definition replaces only the private unsaved draft.
void Form::load(const NamedStyle& style) {
    draft = style; name->value(style.name.c_str());
    auto select = [&](Fl_Choice* field, StyleId id) {
        int index = 0;
        for (std::size_t i = 0; i < state->styles.size(); ++i) if (state->styles[i].id == id) index = static_cast<int>(i) + 1;
        field->value(index);
    };
    select(base, style.based_on); select(next, style.next);
    if (style.id) remove->activate(); else remove->deactivate();
    refresh_preview();
}

// Nested editors modify a copy; Cancel preserves every main-window draft property.
void Form::properties(StylePropertyPage page) {
    try {
        auto value = read();
        if (edit_style_properties(page, value, state, presentation, dark)) draft = std::move(value);
        refresh_preview();
    } catch (const std::exception& error) { fl_alert("%s", presentation.tr(error.what()).c_str()); }
}

// Parse only a private definition. Canonical graph validation remains in the engine.
NamedStyle Form::read() const {
    auto value = draft; value.name = name->value();
    auto id = [&](const Fl_Choice* field) { return field->value() <= 0 ? StyleId{} : state->styles.at(static_cast<std::size_t>(field->value() - 1)).id; };
    value.based_on = id(base); value.next = id(next);
    return value;
}

// Native glyph preview is illustrative; document layout/PDF use the exact font engine.
void Form::refresh_preview() {
    try {
        const auto resolved = style_draft_values(state, read());
        const auto& character = resolved.character;
        Fl_Font face = character.family == "Liberation Serif" ? FL_TIMES : character.family == "Liberation Mono" ? FL_COURIER : FL_HELVETICA;
        if (character.bold) face += 1;
        if (character.italic) face += 2;
        preview->labelfont(face); preview->labelsize(std::clamp(static_cast<int>(character.size / 15), 10, 28));
        preview->copy_label(presentation.tr("Clear styles for your document.\nConsistent formatting on every page.").c_str());
        std::string font = character.family + "  " + point_text(character.size) + " pt";
        if (character.bold) font += "  " + presentation.tr("Bold");
        if (character.italic) font += "  " + presentation.tr("Italic");
        font_summary->copy_label(font.c_str());
        const char* alignment[]{"Left", "Center", "Right", "Justified"};
        const auto& layout = resolved.layout;
        auto placement = FL_ALIGN_INSIDE | FL_ALIGN_WRAP;
        if (layout.alignment == Alignment::left || layout.alignment == Alignment::justified) placement |= FL_ALIGN_LEFT;
        if (layout.alignment == Alignment::right) placement |= FL_ALIGN_RIGHT;
        preview->align(placement);
        const auto paragraph = presentation.tr(alignment[static_cast<int>(layout.alignment)]) + "  |  " + presentation.tr("Before") + " " + point_text(layout.space_before) + " pt  |  " + presentation.tr("After") + " " + point_text(layout.space_after) + " pt";
        paragraph_summary->copy_label(paragraph.c_str());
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
