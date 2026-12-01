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
        Document appearance;
        appearance.edit("Appearance fixture",[&](Edit& edit) {
            edit.insert({1,0},"Under Strike Color High H2O x2");
            auto style = edit.state().paragraphs.front()->style; style.character.size = 280; edit.set_style(1,style);
            CharacterFormatPatch patch; patch.underline = TextLine::double_line; edit.format_characters(1,0,5,patch);
            patch = {}; patch.strike = TextLine::single; edit.format_characters(1,6,12,patch);
            patch = {}; patch.color = 0xc00000; edit.format_characters(1,13,18,patch);
            patch = {}; patch.highlight = 0xffff00; edit.format_characters(1,19,23,patch);
            patch = {}; patch.script = ScriptPosition::subscript; edit.format_characters(1,25,26,patch);
            patch.script = ScriptPosition::superscript; edit.format_characters(1,29,30,patch);
        });
        const auto painted = layout_document(appearance.snapshot(),fonts);
        bool raised = false, lowered = false;
        for (const auto& run : painted.pages.front().lines.front().runs) {
            if (run.style.script == ScriptPosition::superscript) raised = run.baseline_shift < 0 && run.shaped.size < 280;
            if (run.style.script == ScriptPosition::subscript) lowered = run.baseline_shift > 0 && run.shaped.size < 280;
        }
        require(raised && lowered,"Script layout did not retain scaled/shifted canonical runs");
        renderer.write_pdf(painted,output/"appearance.pdf");
        const auto paint_image = renderer.rasterize(painted,0,0,0,600,400,96./1440);
        std::size_t yellow = 0, red = 0;
        for (std::size_t at = 0; at < paint_image.rgb.size(); at += 3) {
            if (paint_image.rgb[at] > 240 && paint_image.rgb[at+1] > 240 && paint_image.rgb[at+2] < 30) ++yellow;
            if (paint_image.rgb[at] > 100 && paint_image.rgb[at+1] < 40 && paint_image.rgb[at+2] < 40) ++red;
        }
        require(yellow > 30 && red > 10,"Authored highlight/text color did not reach actual pixels");
        auto selection_palette = RasterPalette{}; selection_palette.paper = {.1,.3,.6}; selection_palette.ink = {1,1,1}; selection_palette.override_text_paint = true;
        const auto selected_image = renderer.rasterize(painted,0,0,0,600,400,96./1440,selection_palette);
        require(selected_image.rgb != paint_image.rgb,"Selection palette failed to replace authored paint");
        std::ofstream appearance_ppm(output/"appearance.ppm",std::ios::binary);
        appearance_ppm << "P6\n600 400\n255\n";
        appearance_ppm.write(reinterpret_cast<const char*>(paint_image.rgb.data()),static_cast<std::streamsize>(paint_image.rgb.size()));
        require(bool(appearance_ppm),"Cannot write appearance raster");

        Document effects;
        const std::string caps_text = "s\xC3\xA9 \xC5\xBF";
        ParagraphId caps_id = 0, small_id = 0, hidden_id = 0;
        effects.edit("Font effects output",[&](Edit& edit) {
            edit.set_page({12000,15000,600,600,600,600});
            for (int pattern = 0; pattern <= static_cast<int>(TextLine::double_wave); ++pattern) {
                const auto p = pattern ? edit.append_paragraph("Underline words "+std::to_string(pattern)) : ParagraphId{1};
                if (!pattern) edit.insert({p,0},"Underline words 0");
                auto style = find_paragraph(edit.state(),p).style; style.character.size = 360;
                style.character.underline = static_cast<TextLine>(pattern); style.character.underline_color = 0x0070c0;
                style.layout.space_after = 40; edit.set_style(p,style);
            }
            for (int effect = 0; effect < 4; ++effect) {
                const auto p = edit.append_paragraph("Paint effect "+std::to_string(effect));
                auto style = find_paragraph(edit.state(),p).style; style.character.size = 360;
                style.character.shadow = effect == 0; style.character.outline = effect == 1;
                style.character.emboss = effect == 2; style.character.engrave = effect == 3;
                edit.set_style(p,style);
            }
            caps_id = edit.append_paragraph(caps_text);
            CharacterFormatPatch caps_patch; caps_patch.all_caps = true; edit.format_characters(caps_id,0,caps_text.size(),caps_patch);
            small_id = edit.append_paragraph("aBc");
            CharacterFormatPatch small_patch; small_patch.small_caps = true; edit.format_characters(small_id,0,3,small_patch);
            hidden_id = edit.append_paragraph("xsecret y");
            CharacterFormatPatch hidden_patch; hidden_patch.hidden = true; edit.format_characters(hidden_id,1,7,hidden_patch);
        });
        const auto effect_layout = layout_document(effects.snapshot(),fonts);
        require(effect_layout.pages.size() == 1,"Font-effect fixture unexpectedly paginated");
        const auto& effect_lines = effect_layout.pages.front().lines;
        const auto& cap_line = *std::find_if(effect_lines.begin(),effect_lines.end(),[&](const auto& value) { return value.paragraph == caps_id; });
        const auto& cap_run = cap_line.runs.front().shaped;
        const auto reference = shape_run(cap_run.face,"S\xC3\x89 S",cap_run.size);
        require(cap_run.text == caps_text && cap_run.glyphs.size() == reference.glyphs.size() &&
            find_paragraph(*effects.snapshot(),caps_id).text == caps_text,"Display caps changed authored UTF-8");
        for (std::size_t i = 0; i < reference.glyphs.size(); ++i)
            require(cap_run.glyphs[i].id == reference.glyphs[i].id && cap_run.glyphs[i].advance_x == reference.glyphs[i].advance_x,
                "Display caps did not shape uppercase glyphs at original clusters");
        const auto& small_line = *std::find_if(effect_lines.begin(),effect_lines.end(),[&](const auto& value) { return value.paragraph == small_id; });
        require(small_line.runs.size() == 3 && small_line.runs[0].shaped.size == 176 && small_line.runs[1].shaped.size == 220,
            "Synthetic small caps did not preserve original capital size");
        const auto& hidden_line = *std::find_if(effect_lines.begin(),effect_lines.end(),[&](const auto& value) { return value.paragraph == hidden_id; });
        require(std::none_of(hidden_line.runs.begin(),hidden_line.runs.end(),[](const auto& run) { return run.style.hidden; }),
            "Hidden text reached the painter");
        const auto hidden_first = std::find_if(hidden_line.carets.begin(),hidden_line.carets.end(),[](const auto& stop) { return stop.byte_offset == 1; });
        const auto hidden_last = std::find_if(hidden_line.carets.begin(),hidden_line.carets.end(),[](const auto& stop) { return stop.byte_offset == 7; });
        require(hidden_first != hidden_line.carets.end() && hidden_last != hidden_line.carets.end() && hidden_first->x == hidden_last->x,
            "Hidden characters retained width or lost logical caret endpoints");
        renderer.write_pdf(effect_layout,output/"font-effects.pdf");
        const auto effect_image = renderer.rasterize(effect_layout,0,0,0,800,1000,96./1440);
        std::ofstream effect_ppm(output/"font-effects.ppm",std::ios::binary);
        effect_ppm << "P6\n800 1000\n255\n";
        effect_ppm.write(reinterpret_cast<const char*>(effect_image.rgb.data()),static_cast<std::streamsize>(effect_image.rgb.size()));
        require(bool(effect_ppm),"Cannot write font-effect raster");

        std::cout << "PASS actual mixed font faces/sizes, body/cell runs, caret geometry and canonical PDF/raster\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
