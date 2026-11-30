// SPDX-License-Identifier: LGPL-3.0-or-later
#include "presentation.h"
#include "preview-theme.h"
#include <FL/Fl_Widget.H>
#include <stdexcept>

namespace typelior {
std::string Presentation::tr(std::string_view id) const { return translator_ ? translator_(id) : std::string(id); }
void Presentation::translator(Translator callback) { translator_ = std::move(callback); }

// Reuse CSS's palette/ordinary-widget support so menus, fields and buttons agree.
// PageRenderer never reads this stylesheet: paper typography remains authored data.
void Presentation::apply(Fl_Widget& window, bool dark) {
    if (!css_.parse(dark ? preview_dark_css : preview_light_css)) {
        const auto& errors = css_.errors();
        throw std::runtime_error("Cannot parse application theme" + (errors.empty() ? std::string{} : ": " + errors.front()));
    }
    css_.apply_palette();
    css_.apply(window);
    window.redraw();
}
} // namespace typelior
