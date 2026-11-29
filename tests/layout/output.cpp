// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/render.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
using namespace fltk_writer;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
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
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        const auto& page = layout.document->page;
        const double width = page.width / 20., height = page.height / 20.;
        PageRenderer renderer;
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
