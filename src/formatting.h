// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <fltk_writer/formatting.h>

namespace typelior {
// Transitional names for existing application clients. Implementation and public
// contracts belong to fltk-writer; these declarations introduce no second policy.
using fltk_writer::ParagraphFormat;
using fltk_writer::ParagraphFormatPatch;
using fltk_writer::ParagraphPreset;
using fltk_writer::paragraph_presets;
using fltk_writer::paragraph_targets;
using fltk_writer::body_paragraphs;
using fltk_writer::paragraph_format_for;
using fltk_writer::apply_format_to;
using fltk_writer::apply_preset_to;
using fltk_writer::change_indent_to;
using fltk_writer::paragraph_format;
using fltk_writer::apply_format;
using fltk_writer::apply_preset;
using fltk_writer::change_indent;
using fltk_writer::preset_style;
using fltk_writer::preset_definition;
using fltk_writer::ensure_preset;
using fltk_writer::parse_points;
using fltk_writer::point_text;

inline constexpr const char* document_font_families[]{"Liberation Serif", "Liberation Sans", "Liberation Mono"};
// Borrow the application font catalog; paginated builds include OS font metadata.
const std::vector<std::string>& font_families();
} // namespace typelior
