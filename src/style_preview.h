// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/style.h>
#include <memory>
#include <string_view>
class Fl_Widget;
class Fl_Image;
namespace typelior {
// Own only preview resources; the host/FLTK parent owns and outlives the borrowed
// box. A small synthetic document uses canonical layout/fonts/raster, never edits
// the user's document. Context optionally adds dim neighboring paragraphs.
class StylePreview {
public:
    StylePreview(Fl_Widget& box, bool context);
    explicit StylePreview(bool context); // Resource-only mode for table cells.
    ~StylePreview();
    void update(const turjan::ParagraphStyle& style, std::string_view sample = {});
    // fit_width keeps a style-name sample on one line and fits its measured
    // bounds into a gallery tile. Other previews retain their existing wrapping.
    void update(const turjan::ParagraphStyle& style,int width,int height,float density,std::string_view sample,bool fit_width=false);
    Fl_Image* image() const; // Borrowed until next update/destruction; GUI thread.
private:
    struct Data;
    std::unique_ptr<Data> data_;
};
}
