// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
}

// Real mixed-face/size body and cell output; independent PDF/raster inspection
// consumes these artifacts, not a second formatting/layout implementation.
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Supply pinned font directory and isolated output directory");
        const auto directory = std::filesystem::path(argv[1]);
        std::vector<FontBinding> fonts;
        for (const auto* family : {"Serif", "Sans", "Mono"}) for (const auto* face : {"Regular", "Bold", "Italic", "BoldItalic"}) {
            std::ifstream input(directory / (std::string("Liberation") + family + "-" + face + ".ttf"), std::ios::binary);
            require(bool(input), "Cannot read pinned character-layout face");
            const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
            const auto style = std::string(face);
            fonts.push_back({std::string("Liberation ") + family, style.find("Bold") != std::string::npos,
                style.find("Italic") != std::string::npos, {FontFace(bytes)}});
        }
        Document document;
        ParagraphId cell = 0;
        document.edit("Mixed character fixture", [&](Edit& edit) {
            edit.set_page({9000, 6000, 600, 600, 600, 600});
            const std::string text = "plain bold small large cafe\xCC\x81 end";
            edit.insert({1, 0}, text);
            auto word = [&](const char* value, std::size_t length, CharacterFormatPatch patch) {
                const auto first = text.find(value); edit.format_characters(1, first, first + length, patch);
            };
            word("bold", 4, {{}, {}, true, {}});
            word("small", 5, {std::string("Liberation Mono"), 180, {}, true});
            word("large", 5, {std::string("Liberation Sans"), 440, true, {}});
            word("cafe", 6, {{}, 280, true, true});
            const auto table = edit.insert_table(body_story, 1, 1, 1);
            cell = find_story(edit.state(), find_table(edit.state(), table).cells.front()).blocks.front().id;
            edit.insert({cell, 0}, "cell mixed");
            edit.format_characters(cell, 5, 10, {std::string("Liberation Sans"), 320, true, {}});
        });
        const auto layout = layout_document(document.snapshot(), fonts);
        require(layout.pages.size() == 1 && layout.issues.empty(), "Mixed fixture failed to lay out");
        const auto& line = layout.pages[0].lines.front();
        require(line.runs.size() >= 8 && line.height >= 440, "Character spans did not affect shaping/line metrics");
        for (const auto& run : line.runs) {
            const auto& style = character_style_at(find_paragraph(*layout.document, 1), run.first);
            const auto expected = std::find_if(fonts.begin(), fonts.end(), [&](const auto& binding) {
                return binding.family == style.family && binding.bold == style.bold && binding.italic == style.italic;
            });
            require(expected != fonts.end() && run.shaped.size == style.size &&
                run.shaped.face.bytes().size() == expected->faces[0].bytes().size() &&
                std::equal(run.shaped.face.bytes().begin(), run.shaped.face.bytes().end(), expected->faces[0].bytes().begin()),
                "Shaped run uses wrong actual face/size");
        }
        const auto boxes = selection_boxes(layout, {{{1, 6}}, {{1, 10}}});
        require(boxes.size() == 1 && boxes[0].width > 0, "Styled word lost selection geometry");
        const auto hit = hit_test(layout, 0, boxes[0].x + boxes[0].width / 2, boxes[0].y + boxes[0].height / 2);
        require(hit.at.paragraph == 1 && hit.at.byte_offset >= 6 && hit.at.byte_offset <= 10, "Styled word hit missed its caret range");
        bool cell_runs = false;
        for (const auto& item : layout.pages[0].lines) if (item.paragraph == cell && item.runs.size() >= 2) cell_runs = true;
        require(cell_runs, "Cell text bypassed mixed-character shaping");
        // Unpainted characters must retain authored size in line/caret height.
        Document whitespace;
        ParagraphId spaces = 0;
        whitespace.edit("Styled invisible characters", [&](Edit& edit) {
            edit.insert({1, 0}, "a\tb ");
            edit.format_characters(1, 1, 2, {{}, 960, {}, {}});
            spaces = edit.append_paragraph("x ");
            edit.format_characters(spaces, 1, 2, {{}, 840, {}, {}});
        });
        const auto whitespace_layout = layout_document(whitespace.snapshot(), fonts);
        require(whitespace_layout.pages.front().lines[0].height >= 960 &&
            whitespace_layout.pages.front().lines[1].paragraph == spaces && whitespace_layout.pages.front().lines[1].height >= 840,
            "Styled tab/trailing space lost line metrics");
        const auto output = std::filesystem::path(argv[2]);
        std::filesystem::create_directories(output);
        PageRenderer renderer;
        renderer.write_pdf(layout, output / "characters.pdf");
        Document styled;
        StyleId named = 0;
        styled.edit("Named layout", [&](Edit& edit) {
            edit.insert({1, 0}, "style body"); NamedStyle value; value.name = "Layout style";
            value.character.family = "Liberation Sans"; value.character.size = 220;
            named = edit.add_named_style(value); edit.apply_named_style(1, named);
            const auto table = edit.insert_table(body_story, 1, 1, 1);
            const auto p = find_story(edit.state(), find_table(edit.state(), table).cells.front()).blocks.front().id;
            edit.insert({p, 0}, "style cell"); edit.apply_named_style(p, named);
        });
        const auto prior = layout_document(styled.snapshot(), fonts);
        styled.edit("Update named layout", [&](Edit& edit) { auto value = find_named_style(edit.state(), named); value.character.size = 440; edit.update_named_style(value); });
        const auto updated = layout_document(styled.snapshot(), fonts);
        require(prior.pages.front().lines.front().runs.front().shaped.size == 220, "Style update mutated old layout snapshot");
        for (const auto& page : updated.pages) for (const auto& styled_line : page.lines) for (const auto& run : styled_line.runs)
            require(run.shaped.size == 440, "Named style update missed body/cell glyph size");
        renderer.write_pdf(updated, output / "named-style.pdf");
        const auto image = renderer.rasterize(layout, 0, 0, 0, 600, 400, 96. / 1440);
        std::ofstream ppm(output / "direct.ppm", std::ios::binary);
        ppm << "P6\n600 400\n255\n";
        ppm.write(reinterpret_cast<const char*>(image.rgb.data()), static_cast<std::streamsize>(image.rgb.size()));
        require(bool(ppm), "Cannot write mixed-character raster");
        std::cout << "PASS actual mixed font faces/sizes, body/cell runs, caret geometry and canonical PDF/raster\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
