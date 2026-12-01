// SPDX-License-Identifier: LGPL-3.0-or-later
#include "font_chooser.h"
#include "formatting.h"
#include "presentation.h"
#include <fltk_fontchooser/font_chooser.h>
#include <FL/Fl.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_draw.H>
#include <algorithm>
#include <list>
#include <cmath>
#include <cstdint>
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_catalog.h"
#include <turjan/render.h>
#endif
namespace typelior {
void configure_font_sizes(Fl_Input_Choice& chooser) {
    for (auto* size : {"8","9","10","11","12","14","16","18","20","24","28","36","48","72"}) chooser.add(size);
}
namespace {
#ifdef TYPELIOR_PAGED_PREVIEW
struct Sample {
    std::string family;
    int width, height;
    float device;
    turjan::RasterImage pixels;
    std::vector<unsigned char> rgba;
    std::unique_ptr<Fl_RGB_Image> image;
    std::uint32_t tint = 0;
};
// Retain only 48 visible/recent name masks. Loading previews never increases the
// document font generation or forces relayout; exact selected resources are reused.
bool draw_name(const std::string& family,int x,int y,int w,int h,Fl_Color ink) {
    if (std::find(font_families().begin(),font_families().end(),family) == font_families().end()) return false;
    static std::list<Sample> cache;
    const auto device = std::max(1.f,Fl::screen_scale(Fl_Window::current() ? Fl_Window::current()->screen_num() : 0));
    auto at = std::find_if(cache.begin(),cache.end(),[&](const auto& sample) { return sample.family == family && sample.width == w && sample.height == h && sample.device == device; });
    if (at == cache.end()) {
        using namespace turjan;
        const auto font = font_catalog().load({family,260,false,false});
        Document document; document.edit("Font name preview",[&](Edit& edit) { edit.set_page({30000,20000,0,0,0,0}); edit.insert({1,0},family); auto style = edit.state().paragraphs.front()->style; style.character = {family,260,false,false}; edit.set_style(1,style); });
        auto layout = layout_document(document.snapshot(),{font});
        if (layout.pages.empty() || layout.pages.front().lines.empty()) return false;
        layout.pages.front().lines.resize(1);
        const auto scale = 96./1440;
        const auto top = -(h/scale-layout.pages.front().lines.front().height)/2;
        PageRenderer renderer;
        auto pixels = renderer.rasterize(layout,0,0,top,static_cast<int>(std::ceil(w*device)),static_cast<int>(std::ceil(h*device)),scale*device,{{1,1,1},{0,0,0}});
        cache.push_front({family,w,h,device,std::move(pixels),{},nullptr,0});
        std::size_t bytes = 0; for (const auto& sample : cache) bytes += sample.pixels.rgb.size()/3*7;
        while (cache.size() > 1 && (cache.size() > 48 || bytes > 16*1024*1024)) { bytes -= cache.back().pixels.rgb.size()/3*7; cache.pop_back(); }
        at = cache.begin();
    } else cache.splice(cache.begin(),cache,at);
    auto& sample = cache.front();
    unsigned char r,g,b; Fl::get_color(ink,r,g,b);
    const auto tint = (std::uint32_t(r)<<16) | (std::uint32_t(g)<<8) | b;
    if (!sample.image || sample.tint != tint) {
        sample.image.reset(); sample.rgba.resize(sample.pixels.rgb.size()/3*4);
        for (std::size_t i = 0; i < sample.pixels.rgb.size()/3; ++i) { sample.rgba[i*4] = r; sample.rgba[i*4+1] = g; sample.rgba[i*4+2] = b; sample.rgba[i*4+3] = 255-sample.pixels.rgb[i*3]; }
        sample.image = std::make_unique<Fl_RGB_Image>(sample.rgba.data(),sample.pixels.width,sample.pixels.height,4);
        sample.image->scale(w,h,0,1); sample.tint = tint;
    }
    sample.image->draw(x,y); return true;
}
#endif
}
void configure_font_chooser(Fl_Font_Chooser& chooser, Presentation& text, bool inherit) {
    auto families = font_families();
    if (inherit) families.insert(families.begin(),text.tr("Inherit from base style"));
    chooser.fonts(std::move(families));
    static auto recent = std::make_shared<std::vector<std::string>>();
    chooser.recent_history(recent);
    chooser.captions(text.tr("Recent fonts"),text.tr("All fonts"),text.tr("No matching fonts"));
#ifdef TYPELIOR_PAGED_PREVIEW
    chooser.preview(draw_name);
#endif
}
}
