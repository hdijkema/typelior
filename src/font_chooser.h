// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
class Fl_Font_Chooser;
namespace typelior {
class Presentation;
// Configure shared family names, translations and bounded canonical row previews.
// Widget remains parent-owned; the callback uses application-lifetime cache data.
// Inherit adds a literal first option without attempting to render it as a font.
void configure_font_chooser(Fl_Font_Chooser& chooser, Presentation& text, bool inherit = false);
}
