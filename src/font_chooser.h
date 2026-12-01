// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
class Fl_Font_Chooser;
class Fl_Input_Choice;
namespace typelior {
class Presentation;
// Configure shared family names, translations and bounded canonical row previews.
// Widget remains parent-owned; the callback uses application-lifetime cache data.
// Inherit adds a literal first option without attempting to render it as a font.
void configure_font_chooser(Fl_Font_Chooser& chooser, Presentation& text, bool inherit = false);
// Populate a parent-owned native editable point-size choice. Silent setup only;
// caller supplies callbacks, validation and the meaning of an empty value.
void configure_font_sizes(Fl_Input_Choice& chooser);
inline constexpr const char* font_point_sizes[]{"8","9","10","11","12","14","16","18","20","24","28","36","48","72"};
}
