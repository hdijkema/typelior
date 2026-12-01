// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/style.h>
#include <memory>
class Fl_Box;
namespace typelior {
// Own only preview resources; the host/FLTK parent owns and outlives the borrowed
// box. A small synthetic document uses canonical layout/fonts/raster, never edits
// the user's document. Context optionally adds dim neighboring paragraphs.
class StylePreview {
public:
    StylePreview(Fl_Box& box, bool context);
    ~StylePreview();
    void update(const turjan::ParagraphStyle& style);
private:
    struct Data;
    std::unique_ptr<Data> data_;
};
}
