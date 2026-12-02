// SPDX-License-Identifier: LGPL-3.0-or-later
#include "presentation.h"
#include "translations.h"
#include "preview-theme.h"
#include <FL/Fl_Widget.H>
#include <stdexcept>

namespace typelior {
std::string Presentation::tr(std::string_view id) const { return translator_ ? translator_(id) : std::string(dutch_ ? dutch_translation(id) : id); }
void Presentation::translator(Translator callback) { translator_ = std::move(callback); }
// Preset keys are stable host identities. Renamed or custom definitions remain
// authored text even if their names happen to match a GUI message such as Copy.
std::string Presentation::style_caption(std::string_view key,std::string_view name) const {
    constexpr std::string_view keys[]{"preset-0","preset-1","preset-2","preset-3","preset-4","preset-5"};
    constexpr std::string_view names[]{"Normal","Heading 1","Heading 2","Title","Subtitle","Quote"};
    for(std::size_t i=0;i<6;++i) if(key==keys[i] && name==names[i]) return tr(name);
    return std::string(name);
}
// Built-in catalogs are independent of document fonts, layout and persistence.
void Presentation::language(std::string_view tag) {
    if(tag!="en" && tag!="nl") throw std::invalid_argument("Unsupported application language");
    dutch_=tag=="nl"; translator_={};
}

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
