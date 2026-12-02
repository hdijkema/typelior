// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/style.h>
#include <memory>
#include <string_view>
class Fl_Widget;
namespace typelior {
// Own only preview resources; the host/FLTK parent owns and outlives the borrowed
// box. A small synthetic document uses canonical layout/fonts/raster, never edits
// the user's document. Context optionally adds dim neighboring paragraphs.
class StylePreview {
public:
    StylePreview(Fl_Widget& box, bool context);
    ~StylePreview();
    void update(const turjan::ParagraphStyle& style, std::string_view sample = {});
private:
    struct Data;
    std::unique_ptr<Data> data_;
};
}
