// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

// Reusing earlier outline bounds must agree with an independent renderer even
// when an edit moves ink into a narrow clip that the previous bounds missed.
void retained_ink_strips(const LayoutResult& original) {
    PageRenderer retained;
    for(int variant=0;variant<16;++variant) {
        (void)retained.rasterize(original,0,0,0,800,24,1./15);
        auto candidate=original;
        auto& line=candidate.pages[0].lines[0];auto& run=line.runs.front();
        switch(variant) {
        case 0: ++line.first;break; // Source-only metadata leaves physical ink intact.
        case 1: run.shaped.glyphs.front().offset_y+=480;break;
        case 2: run.x+=720;break;
        case 3: line.baseline+=720;break;
        case 4: run.style.highlight=0xffff00;break;
        case 5: run.style.underline=TextLine::double_wave;break;
        case 6: run.style.shadow=true;run.style.outline=true;break;
        case 7: line.vertical_clip=VerticalClip{line.top+60,line.top+120};break;
        case 8: line.horizontal_clip=HorizontalClip{run.x+180,run.x+720};break;
        case 9: line.images.push_back({123,run.x,720,1080,{}});break;
        case 10: line.rules.push_back({run.x,-480,720,40});break;
        case 11: line.background_band=HorizontalClip{run.x,run.x+1440};line.background=0x00ff00;break;
        case 12: run.shaped.properties.scale_percent=160;break;
        case 13: run.shaped.face=FontFace(run.shaped.face.bytes(),0,{},FontSynthesis{false,true});break;
        case 14: line.rotation={CellTextDirection::clockwise,run.x,line.top,line.width,line.height};break;
        case 15: line.clip_to_line=true;run.baseline_shift=-360;break;
        }
        PageRenderer fresh;
        for(int y=0;y<240;y+=24) {
            const auto reused=retained.rasterize(candidate,0,0,y*15,800,24,1./15);
            const auto reference=fresh.rasterize(candidate,0,0,y*15,800,24,1./15);
            require(reused.rgb==reference.rgb,"Retained outline bounds changed clipped raster output");
        }
    }
}
}

// Automatic flow creates multiple pages before a final authored page break.
// All artifacts derive from the same retained immutable LayoutResult.
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Supply pinned font and explicit artifact directory");
        std::ifstream input(argv[1], std::ios::binary);
        std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        FontFace font(bytes);
        Document document;
        document.edit("Synthetic paginated output", [](Edit& edit) {
            edit.insert({1, 0}, "Typelior canonical layout");
            for (int i = 0; i < 80; ++i)
                edit.append_paragraph("Alpha beta gamma delta epsilon zeta eta theta iota kappa lambda office Cafe\xCC\x81. A second sentence causes natural wrapping.");
            const auto last = edit.append_paragraph("Second section");
            ParagraphStyle style;
            style.layout.page_break_before = true;
            edit.set_style(last, style);
        });
        const auto layout = layout_document(document.snapshot(), {{"Liberation Serif", false, false, {font}}});
        require(layout.pages.size() >= 3 && layout.issues.empty(), "Expected automatic and explicit page flow");
        require(layout.pages.size() == 4 && layout.pages[0].lines.size() == 55 && layout.pages[1].lines.size() == 55 &&
                layout.pages[2].lines.size() == 51 && layout.pages[3].lines.size() == 1, "Pinned line/page fixture changed");
        retained_ink_strips(layout);
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        const auto& page = layout.document->page;
        const double width = page.width / 20., height = page.height / 20.;
        PageRenderer renderer;
        require(renderer.text_antialias() == TextAntialias::grayscale,"Default raster antialias must be portable grayscale");
        renderer.text_antialias(TextAntialias::subpixel_rgb);
        bool bad_mode = false;
        try { renderer.text_antialias(static_cast<TextAntialias>(99)); }
        catch (const std::invalid_argument&) { bad_mode = true; }
        require(bad_mode && renderer.text_antialias() == TextAntialias::subpixel_rgb,"Invalid antialias changed the renderer");
        const RasterPalette black{{1,1,1},{0,0,0},true};
        const auto rgb = renderer.rasterize(layout,0,0,0,800,180,96./1440,black);
        renderer.text_antialias(TextAntialias::subpixel_bgr);
        const auto bgr = renderer.rasterize(layout,0,0,0,800,180,96./1440,black);
        renderer.text_antialias(TextAntialias::grayscale);
        const auto gray = renderer.rasterize(layout,0,0,0,800,180,96./1440,black);
        require(renderer.rasterize(layout,0,0,0,800,180,96./1440).rgb == gray.rgb,"Automatic paper text is not black");
        bool lcd = false, reversed = false;
        for (std::size_t p = 0; p < gray.rgb.size(); p += 3) {
            require(gray.rgb[p] == gray.rgb[p+1] && gray.rgb[p] == gray.rgb[p+2],"Gray text contains LCD color fringes");
            lcd = lcd || rgb.rgb[p] != rgb.rgb[p+2];
            reversed = reversed || (rgb.rgb[p] != bgr.rgb[p] && rgb.rgb[p] == bgr.rgb[p+2]);
        }
        require(lcd && reversed && rgb.rgb != gray.rgb,"LCD order did not affect opaque screen rasterization");
        // Bounds must follow actual positioned outlines, even when an accent is
        // deliberately raised outside the nominal line box. Check raster pixels,
        // not only agreement with layout's declared ascent/height.
        auto raised = layout;
        raised.pages[0].lines.resize(1);
        raised.pages[0].lines[0].runs.front().shaped.glyphs.front().offset_y += 480;
        const auto ink = renderer.ink_bounds(raised.pages[0].lines[0]);
        require(ink.has_value(), "Visible glyphs have no ink bounds");
        const auto bounded = renderer.rasterize(raised, 0, 0, 0, 800, 400, 96. / 1440);
        bool visible = false;
        for (int y = 0; y < bounded.height; ++y) for (int x = 0; x < bounded.width; ++x) {
            const auto pixel = (std::size_t(y) * bounded.width + x) * 3;
            if (bounded.rgb[pixel] == 255 && bounded.rgb[pixel + 1] == 255 && bounded.rgb[pixel + 2] == 255) continue;
            visible = true;
            require(x >= std::floor(ink->x * 96 / 1440.) - 2 && x <= std::ceil((ink->x + ink->width) * 96 / 1440.) + 2 &&
                    y >= std::floor(ink->y * 96 / 1440.) - 2 && y <= std::ceil((ink->y + ink->height) * 96 / 1440.) + 2,
                    "Actual glyph ink escaped the measured bounds");
        }
        require(visible, "Ink bound fixture raster is empty");
        const RasterPalette selected{{0, 102. / 255, 204. / 255}, {1, 1, 1}};
        const auto colored = renderer.rasterize(raised, 0, 0, 0, 800, 400, 96. / 1440, selected);
        require(colored.rgb[0] == 0 && colored.rgb[1] == 102 && colored.rgb[2] == 204, "Explicit raster paper palette was ignored");
        bool white_ink = false;
        for (std::size_t pixel = 0; pixel < colored.rgb.size(); pixel += 3)
            if (colored.rgb[pixel] == 255 && colored.rgb[pixel + 1] == 255 && colored.rgb[pixel + 2] == 255) white_ink = true;
        require(white_ink, "Explicit raster ink palette was ignored");
        auto invalid = selected; invalid.ink[0] = 2;
        bool rejected = false;
        try { (void)renderer.rasterize(raised, 0, 0, 0, 800, 400, 96. / 1440, invalid); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Out-of-range raster palette was silently accepted");
        auto empty = raised.pages[0].lines[0]; empty.runs.clear();
        require(!renderer.ink_bounds(empty), "Empty line should not dirty paper");
        renderer.write_pdf(layout, output / "layout.pdf");
        const auto image = renderer.rasterize(layout, 0, 0, 0, static_cast<int>(std::ceil(width * 150 / 72)),
            static_cast<int>(std::ceil(height * 150 / 72)), 150. / 1440);
        std::ofstream ppm(output / "direct.ppm", std::ios::binary);
        ppm << "P6\n" << image.width << ' ' << image.height << "\n255\n";
        ppm.write(reinterpret_cast<const char*>(image.rgb.data()), static_cast<std::streamsize>(image.rgb.size()));
        require(bool(ppm), "Raster reference write failed");
        std::ofstream manifest(output / "geometry.json");
        manifest << std::setprecision(12) << "{\"pages\":" << layout.pages.size() << ",\"width_pt\":" << width
                 << ",\"height_pt\":" << height << ",\"first_page_lines\":[";
        bool comma = false;
        for (const auto& line : layout.pages.front().lines) {
            if (comma) manifest << ',';
            comma = true;
            manifest << '[' << line.top / 20. << ',' << line.height / 20. << ']';
        }
        manifest << "]}\n";
        require(bool(manifest), "Geometry manifest write failed");
        std::cout << "PASS same canonical layout to bitmap/PDF, " << layout.pages.size() << " actual pages\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
