// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_preview.h"
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_RGB_Image.H>
#include <algorithm>
#include <cmath>
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_catalog.h"
#include <turjan/render.h>
#endif
namespace typelior {
struct StylePreview::Data {
    Fl_Widget& box;
    bool context;
#ifdef TYPELIOR_PAGED_PREVIEW
    turjan::PageRenderer renderer;
    turjan::RasterImage pixels{};
    std::unique_ptr<Fl_RGB_Image> image;
    std::optional<turjan::FontBinding> sample_font;
#endif
    Data(Fl_Widget& widget, bool surrounding) : box(widget), context(surrounding) {}
};
StylePreview::StylePreview(Fl_Widget& box, bool context) : data_(std::make_unique<Data>(box, context)) {}
StylePreview::~StylePreview() { data_->box.image(nullptr); }

// A fresh synthetic layout keeps metrics/indents/wrapping identical to document
// output. Only raster palette/context coloring is presentation-specific.
void StylePreview::update(const turjan::ParagraphStyle& style, std::string_view sample) {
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
    const int page_width = data.context ? 11906 : std::max(1440,data.box.w()*15);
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
    const auto scale = std::min(data.context ? double(data.box.w())/page_width : 1./15,
        double(data.box.h())/std::max(1.,bottom-top+120));
    if (!data.context) top = (content_top+bottom)/2-data.box.h()/(2*scale);
    const auto device = std::max(1.f, Fl::screen_scale(data.box.window() ? data.box.window()->screen_num() : 0));
    const int width = static_cast<int>(std::ceil(data.box.w() * device)), height = static_cast<int>(std::ceil(data.box.h() * device));
    auto context = layout;
    std::erase_if(context.pages[page].lines,[&](const auto& line) { return line.paragraph == selected; });
    auto pixels = data.renderer.rasterize(context, page, 0, top, width, height, scale * device, {{1,1,1},{.7,.7,.7},true});
    auto focus = layout;
    std::erase_if(focus.pages[page].lines, [&](const auto& line) { return line.paragraph != selected; });
    const auto ink = data.renderer.rasterize(focus, page, 0, top, width, height, scale * device, {{1,1,1},{0,0,0}});
    for (std::size_t i = 0; i < pixels.rgb.size(); ++i) pixels.rgb[i] = std::min(pixels.rgb[i], ink.rgb[i]);
    data.box.image(nullptr); data.image.reset(); data.pixels = std::move(pixels);
    data.image = std::make_unique<Fl_RGB_Image>(data.pixels.rgb.data(), width, height, 3);
    data.image->scale(data.box.w(), data.box.h(), 0, 1);
    if (sample.empty()) data.box.copy_label(nullptr);
    data.box.image(data.image.get()); data.box.redraw();
#else
    data_->box.copy_label("Exact preview requires the paginated build");
    (void)style;
    (void)sample;
#endif
}
}
