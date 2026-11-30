// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <fltk_css.h>
#include <functional>
#include <string_view>

namespace typelior {
// Concrete app presentation owner. A host can supply gettext through Translator;
// returned strings are copied into widgets. No translator runs on engine workers.
class Presentation {
public:
    using Translator = std::function<std::string(std::string_view)>;
    std::string tr(std::string_view id) const;
    void translator(Translator callback);
    void apply(Fl_Widget& window, bool dark); // GUI chrome only; authored fonts/layout untouched.
    // Borrowed by CSS-aware native controls; this owner outlives all app widgets.
    FLTK_Css& stylesheet() noexcept { return css_; }
private:
    Translator translator_;
    FLTK_Css css_;
};
} // namespace typelior
