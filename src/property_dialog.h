// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "presentation.h"
#include <fltk_css_widgets.h>
#include <fltk_tristate_check_button.h>
#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>
#include <functional>
#include <optional>
namespace typelior::property_ui {
using Check = Fl_Tristate_Check_Button;
// Native parent owns all child widgets; callback context remains on this modal stack.
struct Dialog {
    Fl_Css_Widget<Fl_Double_Window> window;
    int action = 0;
    Dialog(int width, int height, const char* title, Presentation& text) : window(text.stylesheet(), 0, 0, width, height) {
        window.css_classes({"properties"}); window.free_position();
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
inline void option(Fl_Choice& field, const std::string& value) { const auto index = field.add(" "); field.replace(index, value.c_str()); }
inline Fl_Input* input(int x, int y, int width, const char* caption, Presentation& text) {
    auto* field = new Fl_Input(x, y, width, 24); field->copy_label(text.tr(caption).c_str()); return field;
}
inline Fl_Choice* choice(int x, int y, int width, const char* caption, Presentation& text) {
    auto* field = new Fl_Choice(x, y, width, 24); field->copy_label(text.tr(caption).c_str()); return field;
}
inline Check* boolean(int x, int y, int width, const char* caption, std::optional<bool> value, Presentation& text) {
    auto* field = new Check(x, y, width, 22); field->copy_label(text.tr(caption).c_str());
    field->state(value ? (*value ? Check::State::on : Check::State::off) : Check::State::mixed);
    field->copy_tooltip(text.tr("Click or Space: inherit, on, off. A gray dash means inherit from the base style.").c_str());
    return field;
}
inline std::optional<bool> optional(const Check& field) {
    if (field.state() == Check::State::mixed) return {};
    return field.state() == Check::State::on;
}
// Callback-owned function objects live until their modal window has closed.
inline void on_change(Fl_Widget& widget, std::function<void()>& action) {
    widget.when(static_cast<unsigned char>(dynamic_cast<Fl_Button*>(&widget) ? FL_WHEN_RELEASE : FL_WHEN_CHANGED)); widget.callback([](Fl_Widget*, void* p) { (*static_cast<std::function<void()>*>(p))(); }, &action);
}
}
