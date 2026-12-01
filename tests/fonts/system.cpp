// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/font_catalog.h"
#include <turjan/layout_session.h>
#include <turjan/render.h>
#include <chrono>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <thread>
namespace typelior {
using namespace turjan;
namespace {
void require(bool value, const char* text) { if (!value) throw std::runtime_error(text); }
std::shared_ptr<const LayoutResult> wait(LayoutSession& session) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    while (!session.result() && session.error().empty() && std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
    const auto result = session.result(); require(bool(result), session.error().empty() ? "Font layout timed out" : session.error().c_str()); return result;
}
void ppm(const RasterImage& image, const std::filesystem::path& path) {
    std::ofstream file(path, std::ios::binary); file << "P6\n" << image.width << ' ' << image.height << "\n255\n";
    file.write(reinterpret_cast<const char*>(image.rgb.data()), image.rgb.size()); require(bool(file), "Cannot write font proof");
}
}
// Explicit OS-resource qualification; no application/recovery/clipboard is opened.
int system_font_probe(const std::filesystem::path& output) {
    try {
        std::filesystem::create_directories(output); FontCatalog catalog(true);
        require(catalog.families().size() > 3, "System font discovery found no OS families");
        std::string family;
        for (auto name : {"Arial", "Segoe UI", "Times New Roman"}) {
            if (std::find(catalog.families().begin(), catalog.families().end(), name) != catalog.families().end()) { family = name; break; }
        }
        require(!family.empty(), "No standard Windows test family is installed");
        auto document = std::make_shared<Document>();
        document->edit("Font fixture", [&](Edit& edit) {
            edit.set_page({9000,6000,600,600,600,600}); edit.insert({1,0}, "Regular: caf\xC3\xA9");
            edit.append_paragraph("Bold: words"); edit.append_paragraph("Italic: words"); edit.append_paragraph("BoldItalic: words");
        });
        LayoutSession session(document, catalog.bindings()); const auto previous = wait(session);
        for (int i = 0; i < 4; ++i) catalog.ensure({family, 240 + i * 40, bool(i & 1), bool(i & 2)});
        session.set_fonts(catalog.bindings());
        document->edit("Use OS fonts", [&](Edit& edit) {
            for (std::size_t i = 0; i < edit.state().paragraphs.size(); ++i) {
                auto style = edit.state().paragraphs[i]->style; style.character = {family, static_cast<Twips>(240 + i * 40), bool(i & 1), bool(i & 2)};
                edit.set_style(edit.state().paragraphs[i]->id, style);
            }
        });
        const auto layout = wait(session); require(layout->document == document->snapshot() && previous->document != layout->document, "Old font job became current");
        const auto revision = document->snapshot();
        session.set_fonts(catalog.bindings()); const auto refreshed = wait(session);
        require(document->snapshot() == revision && refreshed->document == revision, "Resource refresh changed authored state");
        bool invalid = false; try { session.set_fonts({}); } catch (const std::invalid_argument&) { invalid = true; }
        require(invalid && session.result() == refreshed, "Invalid font update discarded usable layout");
        PageRenderer renderer; renderer.write_pdf(*refreshed, output / "os-fonts.pdf");
        ppm(renderer.rasterize(*refreshed,0,0,0,600,400,96./1440), output / "direct.ppm");
        bool variable_test = false;
        if (std::find(catalog.families().begin(), catalog.families().end(), "Bahnschrift") != catalog.families().end()) {
            catalog.ensure({"Bahnschrift",240,false,false});
            for (const auto& binding : catalog.bindings()) if (binding.family == "Bahnschrift") {
                const auto& original = binding.faces.front(); std::vector<FontVariation> axes(original.variations().begin(), original.variations().end());
                for (auto& axis : axes) if (axis.tag == 0x77676874) { axis.value = 700; variable_test = true; }
                if (variable_test) {
                    FontFace varied(original.bytes(), original.index(), axes);
                    Document variable; variable.edit("Variable fixture", [](Edit& edit) { edit.set_page({9000,6000,600,600,600,600}); edit.insert({1,0}, "Variable weight: words"); });
                    const auto regular = layout_document(variable.snapshot(), {{"Liberation Serif",false,false,{original}}});
                    const auto bold = layout_document(variable.snapshot(), {{"Liberation Serif",false,false,{varied}}});
                    const auto raster = renderer.rasterize(bold,0,0,0,600,400,96./1440);
                    require(raster.rgb != renderer.rasterize(regular,0,0,0,600,400,96./1440).rgb, "Variable axes did not change glyph ink");
                    renderer.write_pdf(bold, output / "variable.pdf"); ppm(raster, output / "variable.ppm");
                }
                break;
            }
        }
        std::ofstream report(output / "report.txt"); report << "families=" << catalog.families().size() << "\nfamily=" << family << "\nvariable=" << variable_test << '\n';
        std::cout << "PASS " << catalog.families().size() << " OS/bundled families; real " << family << " faces and resource generation; variable=" << variable_test << '\n';
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
}
