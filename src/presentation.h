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
    // Localize unchanged built-in preset captions only; preserve authored names.
    std::string style_caption(std::string_view key, std::string_view name) const;
    void translator(Translator callback);
    // Select built-in en/nl chrome; clears a previous translator override.
    // Unsupported tags throw without changing the current language/callback.
    void language(std::string_view tag);
    std::string_view language() const noexcept { return dutch_ ? "nl" : "en"; }
    void apply(Fl_Widget& window, bool dark); // GUI chrome only; authored fonts/layout untouched.
    // Borrowed by CSS-aware native controls; this owner outlives all app widgets.
    FLTK_Css& stylesheet() noexcept { return css_; }
private:
    Translator translator_;
    bool dutch_ = false;
    FLTK_Css css_;
};
} // namespace typelior
