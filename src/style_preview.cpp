// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_preview.h"
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_RGB_Image.H>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_catalog.h"
#include <turjan/render.h>
#endif
namespace typelior {
struct StylePreview::Data {
    Fl_Widget* box;
    bool context;
#ifdef TYPELIOR_PAGED_PREVIEW
    turjan::PageRenderer renderer;
    turjan::RasterImage pixels{};
    std::unique_ptr<Fl_RGB_Image> image;
    std::optional<turjan::FontBinding> sample_font;
#endif
    Data(Fl_Widget* widget, bool surrounding) : box(widget), context(surrounding) {}
};
StylePreview::StylePreview(Fl_Widget& box, bool context) : data_(std::make_unique<Data>(&box, context)) {}
StylePreview::StylePreview(bool context) : data_(std::make_unique<Data>(nullptr,context)) {}
StylePreview::~StylePreview() { if (data_->box) data_->box->image(nullptr); }

// A fresh synthetic layout keeps metrics/indents/wrapping identical to document
// output. Only raster palette/context coloring is presentation-specific.
void StylePreview::update(const turjan::ParagraphStyle& style, std::string_view sample) {
    auto* box=data_->box;
    if (!box) throw std::logic_error("Resource preview needs explicit cell dimensions");
    update(style,std::max(1,box->w()-Fl::box_dw(box->box())),std::max(1,box->h()-Fl::box_dh(box->box())),
        Fl::screen_scale(box->window() ? box->window()->screen_num() : 0),sample);
}

// Render one synthetic sample without requiring an invisible widget per cell.
void StylePreview::update(const turjan::ParagraphStyle& style,int logical_width,int logical_height,float density,std::string_view sample,bool fit_width) {
    if(logical_width<1 || logical_height<1 || !std::isfinite(density) || density<=0)
        throw std::invalid_argument("Preview dimensions and density must be positive");
#ifdef TYPELIOR_PAGED_PREVIEW
    using namespace turjan;
    auto& data = *data_;
    auto& catalog = font_catalog();
    std::vector<FontBinding> fonts;
    if (sample.empty()) { catalog.ensure(style.character); fonts = catalog.bindings(); }
    else {
        const auto& c = style.character;
        if (!data.sample_font || data.sample_font->family != c.family || data.sample_font->bold != c.bold || data.sample_font->italic != c.italic)
            data.sample_font = catalog.load(c);
        fonts.push_back(*data.sample_font);
    }
    const bool fitted_name=fit_width && !data.context && !sample.empty();
    const int page_width = data.context ? 11906 : fitted_name ? 1000000 : std::max(1440,logical_width*15);
    Document document;
    ParagraphId selected = 1;
    document.edit("Style preview", [&](Edit& edit) {
        edit.set_page({page_width, 40000, sample.empty() ? 540 : 90, sample.empty() ? 540 : 90, 180, 180});
        if (data.context) {
            edit.insert({1, 0}, "Previous paragraph. Text surrounds the selected style, showing its place in a document. Previous paragraph. Text surrounds the selected style.");
            selected = edit.append_paragraph("The writer finds the right words and gives each paragraph a clear place on the page.");
            edit.append_paragraph("Following paragraph. The document continues with ordinary text. Following paragraph. The document continues with ordinary text.");
        } else edit.insert({1, 0}, sample.empty() ? "AaBbCc 123 — Text" : sample);
        auto example = style;
        if (!data.context) {
            example.layout = {}; example.layout.alignment = sample.empty() ? Alignment::center : style.layout.alignment;
            if (!sample.empty()) example.character.hidden = false;
        }
        edit.set_style(selected, example);
    });
    auto layout = layout_document(document.snapshot(), fonts);
    std::size_t page = 0;
    for (std::size_t i = 0; i < layout.pages.size(); ++i)
        if (std::any_of(layout.pages[i].lines.begin(), layout.pages[i].lines.end(), [&](const auto& line) { return line.paragraph == selected; })) { page = i; break; }
    double top = 40000, bottom = 0;
    for (const auto& line : layout.pages[page].lines) { top = std::min(top, line.top); bottom = std::max(bottom, line.top + line.height); }
    const double content_top = top;
    top = std::max(0., top - 120);
    auto scale = std::min(data.context ? double(logical_width)/page_width : 1./15,
        double(logical_height)/std::max(1.,bottom-top+120));
    double left=0;
    if(fitted_name) {
        double content_left=page_width,content_right=0;
        for(const auto& line : layout.pages[page].lines) {
            content_left=std::min(content_left,line.left);
            content_right=std::max(content_right,line.left+line.width);
        }
        const auto content_width=content_right-content_left;
        scale=std::min(scale,double(logical_width)/std::max(1.,content_width+180));
        left=content_left-(logical_width/scale-content_width)/2;
    }
    if (!data.context) top = (content_top+bottom)/2-logical_height/(2*scale);
    const auto device = std::max(1.f,density);
    const int width = static_cast<int>(std::ceil(logical_width * device)), height = static_cast<int>(std::ceil(logical_height * device));
    auto context = layout;
    std::erase_if(context.pages[page].lines.write(),[&](const auto& line) { return line.paragraph == selected; });
    auto pixels = data.renderer.rasterize(context, page, left, top, width, height, scale * device, {{1,1,1},{.7,.7,.7},true});
    auto focus = layout;
    std::erase_if(focus.pages[page].lines.write(), [&](const auto& line) { return line.paragraph != selected; });
    const auto ink = data.renderer.rasterize(focus, page, left, top, width, height, scale * device, {{1,1,1},{0,0,0}});
    for (std::size_t i = 0; i < pixels.rgb.size(); ++i) pixels.rgb[i] = std::min(pixels.rgb[i], ink.rgb[i]);
    if (data.box) data.box->image(nullptr);
    data.image.reset(); data.pixels = std::move(pixels);
    data.image = std::make_unique<Fl_RGB_Image>(data.pixels.rgb.data(), width, height, 3);
    data.image->scale(logical_width,logical_height,0,1);
    if (data.box) {
        if (sample.empty()) data.box->copy_label(nullptr);
        data.box->image(data.image.get()); data.box->redraw();
    }
#else
    if (data_->box) data_->box->copy_label("Exact preview requires the paginated build");
    (void)style;
    (void)sample;
    (void)logical_width; (void)logical_height; (void)density; (void)fit_width;
#endif
}
Fl_Image* StylePreview::image() const {
#ifdef TYPELIOR_PAGED_PREVIEW
    return data_->image.get();
#else
    return nullptr;
#endif
}
}
