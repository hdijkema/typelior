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
        const auto generation = catalog.generation();
        const auto preview = catalog.load({family,240,false,false});
        require(preview.family == family && catalog.generation() == generation,"Preview load changed document font generation");
        Document marker_fixture;
        marker_fixture.edit("Marker-only font",[&](Edit& edit) {
            const auto note=edit.insert_note({1,0},AnchoredKind::footnote);
            NoteMarker marker;marker.style.family=family;marker.style.italic=true;marker.style.script=ScriptPosition::superscript;
            edit.set_note_marker(note,marker);
        });
        catalog.ensure_document(marker_fixture.snapshot());
        const auto marker_bindings=catalog.bindings();
        require(std::any_of(marker_bindings.begin(),marker_bindings.end(),[&](const auto& b) {return b.family==family && b.italic && !b.bold;}),"Marker-only font was not retained");
        require(!layout_document(marker_fixture.snapshot(),catalog.bindings()).pages.empty(),"Marker-only font did not lay out");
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
        // Qualify the exact family/point size reported by the user at physical
        // DPI scales. Every raster consumes the same immutable glyph layout.
        if (std::find(catalog.families().begin(),catalog.families().end(),"Times New Roman") != catalog.families().end()) {
            const auto times = catalog.load({"Times New Roman",240,false,false});
            Document sample;
            sample.edit("Times raster fixture",[&](Edit& edit) {
                edit.set_page({9000,6000,600,600,600,600});
                edit.insert({1,0},"Times New Roman 12 pt. Dunne letters: minimum illl. Nederlands schrijven op papier.");
                auto style = find_paragraph(edit.state(),1).style; style.character = {"Times New Roman",240,false,false}; edit.set_style(1,style);
            });
            const auto exact = layout_document(sample.snapshot(),{times});
            renderer.write_pdf(exact,output/"times-12.pdf");
            for (int dpi : {100,125,150,200}) {
                const double factor = dpi/100.;
                ppm(renderer.rasterize(exact,0,0,0,static_cast<int>(600*factor),static_cast<int>(120*factor),96./1440*factor),
                    output/("times-12-"+std::to_string(dpi)+".ppm"));
                renderer.text_antialias(TextAntialias::grayscale_hinted);
                ppm(renderer.rasterize(exact,0,0,0,static_cast<int>(600*factor),static_cast<int>(120*factor),96./1440*factor),
                    output/("times-12-hinted-"+std::to_string(dpi)+".ppm"));
                renderer.text_antialias(TextAntialias::subpixel_rgb);
                ppm(renderer.rasterize(exact,0,0,0,static_cast<int>(600*factor),static_cast<int>(120*factor),96./1440*factor),
                    output/("times-12-lcd-"+std::to_string(dpi)+".ppm"));
                renderer.text_antialias(TextAntialias::grayscale);
            }
        }
        for (const auto& binding : catalog.bindings()) if (binding.family == family)
            require(binding.faces.front().synthesis() == FontSynthesis{}, "Real face was unnecessarily synthesized");
        const bool century = std::find(catalog.families().begin(), catalog.families().end(), "Century") != catalog.families().end();
        // Always qualify fallback with pinned regular outlines; additionally use
        // the actual reported family when installed, without requiring Office.
        for (const auto& name : {std::string("Synthetic Serif"), std::string("Century")}) {
            if (name == "Century" && !century) continue;
            std::vector<FontBinding> fonts;
            for (int i = 0; i < 4; ++i) {
                const bool bold = bool(i & 1), italic = bool(i & 2);
                if (name == "Century") {
                    catalog.ensure({name,240,bold,italic});
                    for (const auto& binding : catalog.bindings()) if (binding.family == name && binding.bold == bold && binding.italic == italic) fonts.push_back(binding);
                } else {
                    for (const auto& binding : catalog.bindings()) if (binding.family == "Liberation Serif" && !binding.bold && !binding.italic) {
                        const auto& base = binding.faces.front();
                        fonts.push_back({name,bold,italic,{FontFace(base.bytes(),base.index(),base.variations(),{bold,italic})}});
                        break;
                    }
                }
            }
            require(fonts.size() == 4, "Missing fallback face binding");
            const auto normal = shape_run(fonts[0].faces.front(), "Words", 240);
            const auto strong = shape_run(fonts[1].faces.front(), "Words", 240);
            double normal_width = 0, strong_width = 0;
            for (const auto& glyph : normal.glyphs) normal_width += glyph.advance_x;
            for (const auto& glyph : strong.glyphs) strong_width += glyph.advance_x;
            if (fonts[1].faces.front().synthesis().bold) require(strong_width > normal_width, "Synthetic bold did not affect canonical advances");
            // Same glyph/point size isolates actual ink from advance or label changes.
            Document glyph; glyph.edit("Fallback ink", [](Edit& edit) { edit.set_page({9000,6000,600,600,600,600}); edit.insert({1,0}, "I"); auto style = edit.state().paragraphs.front()->style; style.character.size = 960; edit.set_style(1, style); });
            std::vector<RasterImage> samples;
            std::vector<std::uint64_t> darkness;
            for (const auto& font : fonts) {
                const auto ink = layout_document(glyph.snapshot(), {{"Liberation Serif",false,false,{font.faces.front()}}});
                samples.push_back(renderer.rasterize(ink,0,0,0,600,400,96./1440));
                std::uint64_t total = 0; for (auto channel : samples.back().rgb) total += 255 - channel;
                darkness.push_back(total);
            }
            require(darkness[0] && darkness[1] > darkness[0] * 1.1, "Bold fallback did not make actual glyph ink heavier");
            require(samples[0].rgb != samples[2].rgb, "Italic fallback did not change actual glyph outlines");
            Document sample(document->checkpoint());
            sample.edit("Fallback styles", [&](Edit& edit) {
                for (const auto& paragraph : edit.state().paragraphs) {
                    auto style = paragraph->style; style.character.family = name; edit.set_style(paragraph->id, style);
                }
            });
            const auto result = layout_document(sample.snapshot(), fonts);
            const auto stem = name == "Century" ? "century" : "synthetic";
            renderer.write_pdf(result, output / (std::string(stem) + ".pdf"));
            ppm(renderer.rasterize(result,0,0,0,600,400,96./1440), output / (std::string(stem) + ".ppm"));
        }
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
        std::ofstream report(output / "report.txt"); report << "families=" << catalog.families().size() << "\nfamily=" << family << "\nvariable=" << variable_test << "\ncentury=" << century << '\n';
        std::cout << "PASS " << catalog.families().size() << " OS/bundled families; real " << family << " faces and resource generation; variable=" << variable_test << '\n';
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
}
