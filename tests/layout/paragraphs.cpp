// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Exception, class Action> void rejects(Action action) {
    try { action(); } catch (const Exception&) { return; }
    throw std::runtime_error("Expected layout rejection was absent");
}
std::vector<const LineBox*> lines(const LayoutResult& layout) {
    std::vector<const LineBox*> result;
    for (const auto& page : layout.pages) for (const auto& line : page.lines) result.push_back(&line);
    return result;
}

// Compare semantic geometry rather than elapsed time or a repeat of the fitter's
// arithmetic. A fresh layout after undo must match the retained original output.
void same_geometry(const LayoutResult& first, const LayoutResult& second) {
    require(first.pages.size() == second.pages.size(), "Fresh layouts differ in page count");
    const auto a = lines(first), b = lines(second);
    require(a.size() == b.size(), "Fresh layouts differ in line count");
    for (std::size_t i = 0; i < a.size(); ++i) {
        require(a[i]->paragraph == b[i]->paragraph && a[i]->first == b[i]->first && a[i]->last == b[i]->last &&
                a[i]->left == b[i]->left && a[i]->top == b[i]->top && a[i]->baseline == b[i]->baseline &&
                a[i]->width == b[i]->width && a[i]->height == b[i]->height && a[i]->runs.size() == b[i]->runs.size(),
                "Fresh line geometry differs");
        for (std::size_t j = 0; j < a[i]->runs.size(); ++j)
            require(a[i]->runs[j].x == b[i]->runs[j].x && a[i]->runs[j].shaped.text == b[i]->runs[j].shaped.text &&
                    a[i]->runs[j].shaped.glyphs == b[i]->runs[j].shaped.glyphs, "Fresh canonical glyph geometry differs");
    }
}

// Exercise actual greedy line/page flow and its stored hit/selection geometry,
// including Unicode clusters, soft breaks, tabs and real bidi paragraph analysis.
void scenarios(const FontFace& face, const FontFace& latin_only, const FontFace& no_carets) {
    const std::vector<FontBinding> fonts{{"Liberation Serif", false, false, {face}}};
    Document document;
    ParagraphStyle style;
    PageSetup page{2400, 1800, 240, 240, 240, 240};
    document.edit("Physical input", [&](Edit& e) {
        e.set_page(page);
        e.insert({1, 0}, "Alpha beta gamma delta epsilon zeta eta theta iota kappa lambda.");
    });
    const auto snapshot = document.snapshot();
    const auto layout = layout_document(snapshot, fonts);
    const auto all = lines(layout);
    require(all.size() > 2 && !layout.pages.empty() && layout.issues.empty(), "Real paragraph flow did not wrap");
    std::size_t offset = 0;
    for (const auto* line : all) {
        require(line->first == offset && line->last > line->first && line->width <= 1920.001, "Wrapped logical coverage/width changed");
        offset = line->last;
        require(line->top >= 240 && line->top + line->height <= 1560.001, "Line exceeded physical body");
        for (const auto& caret : line->carets) {
            const auto hit = hit_test(layout, static_cast<std::size_t>(std::find_if(layout.pages.begin(), layout.pages.end(),
                [&](const auto& p) { return std::any_of(p.lines.begin(), p.lines.end(), [&](const auto& candidate) { return &candidate == line; }); }) - layout.pages.begin()),
                caret.x, line->top + line->height / 2);
            require(hit.at.paragraph == 1, "Hit escaped paragraph");
            const auto boundaries = grapheme_boundaries(find_paragraph(*snapshot, 1).text);
            require(std::binary_search(boundaries.begin(), boundaries.end(), hit.at.byte_offset), "Hit split a grapheme");
        }
    }
    require(offset == find_paragraph(*snapshot, 1).text.size(), "Paragraph bytes lost during wrapping");
    const auto repeated = layout_document(snapshot, fonts);
    same_geometry(layout, repeated);
    require(layout.document == snapshot && document.snapshot() == snapshot, "Layout changed document/history");
    const auto selected = selection_boxes(layout, {{{1, 4}}, {{1, 0}}});
    require(!selected.empty() && selected.front().width > 0, "Reversed logical selection lost geometry");

    Document breaks;
    breaks.edit("Soft lines", [&](Edit& e) {
        e.insert({1, 0}, "e\xCC\x81\nSecond\n");
        e.append_paragraph("New paragraph");
    });
    auto soft = layout_document(breaks.snapshot(), fonts);
    const auto soft_lines = lines(soft);
    require(soft_lines.size() == 4 && soft_lines[0]->last == 3 && soft_lines[1]->first == 4 && soft_lines[2]->first == 11,
            "Soft break or trailing empty line collapsed into a paragraph");
    for (const auto& caret : soft_lines[0]->carets) require(caret.byte_offset == 0 || caret.byte_offset == 3, "Accent caret split cluster");
    rejects<std::invalid_argument>([&] { selection_boxes(soft, {{{1, 1}}, {{1, 3}}}); });

    Document tabs;
    tabs.edit("Tabs", [&](Edit& e) {
        e.insert({1, 0}, "A\tB\tC");
        style.layout.tabs = {1440, 2880};
        e.set_style(1, style);
    });
    auto tabbed = layout_document(tabs.snapshot(), fonts);
    const auto& tab_line = tabbed.pages.front().lines.front();
    bool at_first = false, at_second = false;
    for (const auto& caret : tab_line.carets) {
        if (caret.byte_offset == 2) at_first = std::abs(caret.x - 2880) < .01;
        if (caret.byte_offset == 4) at_second = std::abs(caret.x - 4320) < .01;
    }
    require(at_first && at_second, "Explicit left tabs did not use authored twips");
    Document spacing;
    spacing.edit("Spacing and indents", [](Edit& e) {
        e.insert({1, 0}, "First\nNext");
        ParagraphStyle indented;
        indented.layout.left_indent = 480;
        indented.layout.first_line_indent = -120;
        indented.layout.space_before = 60;
        indented.layout.space_after = 80;
        e.set_style(1, indented);
        const auto following = e.append_paragraph("Following");
        ParagraphStyle centered;
        centered.layout.space_before = 20;
        centered.layout.alignment = Alignment::center;
        e.set_style(following, centered);
    });
    const auto spaced = layout_document(spacing.snapshot(), fonts);
    const auto spaced_lines = lines(spaced);
    require(spaced_lines.size() == 3 && spaced_lines[0]->left == 1800 && spaced_lines[1]->left == 1920 &&
            spaced_lines[0]->top == 1500, "Hanging indent or initial spacing changed");
    require(std::abs(spaced_lines[2]->top - (spaced_lines[1]->top + spaced_lines[1]->height + 100)) < .001,
            "Paragraph before/after spacing did not combine according to the basic profile");
    require(std::abs(spaced_lines[2]->left + spaced_lines[2]->width / 2 - 11906 / 2.) < .001,
            "Center alignment did not use physical page coordinates");

    // Signed side indents extend into the page margins; caret/hit geometry must
    // use those same coordinates without clipping at the ordinary body origin.
    Document outdent;
    outdent.edit("Signed paragraph margins",[](Edit& edit) {
        edit.insert({1,0},"Margin text\nSecond line");
        auto style=find_paragraph(edit.state(),1).style;
        style.layout.left_indent=-142; style.layout.right_indent=-284; style.layout.first_line_indent=-72;
        edit.set_style(1,style);
    });
    const auto outside=layout_document(outdent.snapshot(),fonts); const auto outside_lines=lines(outside);
    require(outside.issues.empty() && outside_lines.size()==2 && outside_lines[0]->left==1226 && outside_lines[1]->left==1298,
        "Signed side/first-line indents did not preserve physical origins");
    const auto hit=hit_test(outside,0,1226,outside_lines[0]->top+outside_lines[0]->height/2);
    require(hit.at.paragraph==1 && hit.at.byte_offset==0,"Margin outdent cannot be hit at its real origin");

    Document bidi;
    bidi.edit("Mixed bidi", [](Edit& e) { e.insert({1, 0}, "abc \xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D 123"); });
    const std::vector<FontBinding> fallback{{"Liberation Serif", false, false, {latin_only, face}}};
    require(!shape_run(latin_only, "\xD7\xA9", 220, {RunDirection::right_to_left, "Hebr", "he"}).missing_clusters.empty(),
            "Fallback fixture unexpectedly covers Hebrew");
    const auto mixed = layout_document(bidi.snapshot(), fallback);
    bool has_ltr = false, has_rtl = false, used_fallback = false;
    double number_x = -1, hebrew_x = -1;
    for (const auto& run : mixed.pages.front().lines.front().runs) {
        has_rtl |= run.shaped.properties.direction == RunDirection::right_to_left;
        has_ltr |= run.shaped.properties.direction == RunDirection::left_to_right;
        used_fallback |= run.shaped.face.bytes().size() == face.bytes().size();
        require(run.shaped.missing_clusters.empty(), "Mixed bidi lost coverage");
        if (run.shaped.text.find("123") != std::string::npos) number_x = run.x;
        if (run.shaped.properties.direction == RunDirection::right_to_left) hebrew_x = run.x;
    }
    require(has_ltr && has_rtl && used_fallback, "Paragraph bidi/itemization or explicit fallback missing");
    require(number_x >= 0 && hebrew_x > number_x, "Mixed bidi visual run order is incorrect");
    require(!selection_boxes(mixed, {{{1, 4}}, {{1, 12}}}).empty(), "RTL selection has no physical geometry");
    Document ligature;
    ligature.edit("Ligature caret", [](Edit& e) { e.insert({1, 0}, "fi"); });
    const auto exact = layout_document(ligature.snapshot(), {{"Liberation Serif", false, false, {latin_only}}});
    const auto approximate = layout_document(ligature.snapshot(), {{"Liberation Serif", false, false, {no_carets}}});
    const auto& fi_line = exact.pages.front().lines.front();
    require(fi_line.runs.front().shaped.glyphs.size() == 1, "Test fixture did not form its authored fi ligature");
    const auto design_advance = fi_line.width * 2048 / 220;
    const auto expected_caret = 1440 + std::floor(design_advance / 3) * 220 / 2048;
    bool font_caret = false, fallback_caret = false;
    for (const auto& stop : fi_line.carets)
        if (stop.byte_offset == 1) font_caret |= !stop.approximate && std::abs(stop.x - expected_caret) < .001;
    for (const auto& stop : approximate.pages.front().lines.front().carets)
        if (stop.byte_offset == 1) fallback_caret |= stop.approximate;
    require(font_caret && fallback_caret, "GDEF versus approximate ligature geometry was not distinguished");
    Document combining_fallback;
    combining_fallback.edit("Whole-cluster fallback", [](Edit& e) { e.insert({1, 0}, "e\xCC\x81"); });
    const auto fallback_accent = layout_document(combining_fallback.snapshot(), fallback);
    const auto& accent_runs = fallback_accent.pages.front().lines.front().runs;
    require(accent_runs.size() == 1 && accent_runs.front().shaped.text == "e\xCC\x81" &&
            accent_runs.front().shaped.face.bytes().size() == face.bytes().size(), "Fallback split a combining grapheme");

    Document pagination;
    ParagraphId second = 0;
    pagination.edit("Page-break request", [&](Edit& e) {
        e.insert({1, 0}, "First page");
        second = e.append_paragraph("Second page");
        ParagraphStyle next;
        next.layout.page_break_before = true;
        next.layout.alignment = Alignment::right;
        e.set_style(second, next);
    });
    const auto paged = layout_document(pagination.snapshot(), fonts);
    require(paged.pages.size() == 2 && paged.pages[1].lines.front().paragraph == second, "Authored page break not honored");
    Document automatic;
    automatic.edit("Automatic page flow", [&](Edit& e) {
        e.set_page(page);
        e.insert({1, 0}, "Line");
        for (int i = 0; i < 30; ++i) e.append_paragraph("Line");
    });
    const auto flowed = layout_document(automatic.snapshot(), fonts);
    require(flowed.pages.size() > 1 && flowed.issues.empty() && lines(flowed).size() == 31,
            "Automatic pagination lost lines or stayed on one page");
    const auto& right = paged.pages[1].lines.front();
    require(std::abs(right.left + right.width - (11906 - 1440)) < .001, "Right alignment changed physical edge");
    document.edit("Edit before fresh layout", [](Edit& e) { e.insert({1, 0}, "Prefix "); });
    require(document.undo(), "Layout input cannot undo");
    same_geometry(layout, layout_document(document.snapshot(), fonts));
    document.edit("Justify", [&](Edit& e) {
        ParagraphStyle justified;
        justified.layout.alignment = Alignment::justified;
        e.set_style(1, justified);
    });
    const auto justified = layout_document(document.snapshot(), fonts);
    bool stretched = false;
    for (const auto* line : lines(justified)) if (line->last < offset && std::abs(line->width - 1920) < .001) stretched = true;
    require(stretched, "Word-space justification did not fill a wrapped line");
    require(layout.document == snapshot, "Older layout snapshot changed after later edit");

    Document missing;
    missing.edit("Uncovered scalar", [](Edit& e) { e.insert({1, 0}, "\xF4\x8F\xBF\xBF"); });
    rejects<std::runtime_error>([&] { layout_document(missing.snapshot(), fonts); });
    Document controls;
    controls.edit("Unsupported source break control", [](Edit& e) { e.insert({1, 0}, "First\xE2\x80\xA8Second"); });
    const auto control_source = controls.snapshot();
    rejects<std::invalid_argument>([&] { layout_document(control_source, fonts); });
    require(controls.snapshot() == control_source, "Unsupported layout control rewrote source text");
    controls.edit("Discretionary hyphen", [](Edit& e) {
        e.erase(1, 0, e.state().paragraphs.front()->text.size());
        e.insert({1, 0}, "alpha\xC2\xAD" "beta");
    });
    const auto unbroken=layout_document(controls.snapshot(),fonts);const auto plain=shape_run(face,"alphabeta",220);
    double plain_width=0;for(const auto& glyph:plain.glyphs) plain_width+=glyph.advance_x;
    require(unbroken.pages.front().lines.size()==1 && std::abs(unbroken.pages.front().lines.front().width-plain_width)<.001,"An interior discretionary hyphen painted or changed word advance");
    const auto hyphenated=shape_run(face,"alpha-",220);double break_width=0;for(const auto& glyph:hyphenated.glyphs) break_width+=glyph.advance_x;
    controls.edit("Constrain discretionary break",[&](Edit& e) {auto page=e.state().page;page.margin_left=page.margin_right=100;page.width=static_cast<Twips>(std::ceil(break_width))+202;e.set_page(page);});
    const auto conditional=layout_document(controls.snapshot(),fonts);const auto discretionary=lines(conditional);
    require(discretionary.size()==2 && discretionary[0]->last==7 && discretionary[1]->first==7,"Discretionary break lost its source UTF-8 coordinates");
    const auto hyphen=shape_run(face,"-",220).glyphs.front().id;
    require(discretionary[0]->runs.back().shaped.glyphs.back().id==hyphen && find_paragraph(*controls.snapshot(),1).text=="alpha\xC2\xAD" "beta","Conditional hyphen did not paint or rewrote authored text");
    rejects<std::invalid_argument>([&] { layout_document(pagination.snapshot(), {}); });
    rejects<std::out_of_range>([&] { hit_test(layout, layout.pages.size(), 0, 0); });
    Document rich;
    rich.edit("Basic table layout", [](Edit& e) { e.insert_table(body_story, 1, 1, 1); });
    require(layout_document(rich.snapshot(), fonts).pages.front().cells.size() == 1, "Basic table has no canonical geometry");
    rich.edit("Nested table", [](Edit& e) { e.insert_table(e.state().tables.front().cells.front(), 0, 1, 1); });
    require(layout_document(rich.snapshot(), fonts).pages.front().cells.size() == 2, "Nested table has no canonical geometry");
    rich.edit("Unsupported cell page break", [](Edit& e) {
        const auto cell = e.state().tables.back().cells.front();
        const auto paragraph = find_story(e.state(), cell).blocks.front().id;
        auto style = find_paragraph(e.state(), paragraph).style; style.layout.page_break_before = true; e.set_style(paragraph, style);
    });
    rejects<std::invalid_argument>([&] { layout_document(rich.snapshot(), fonts); });
    Document overflow;
    overflow.edit("Oversized glyph", [&](Edit& e) {
        e.set_page(page);
        e.insert({1, 0}, "W");
        ParagraphStyle large;
        large.character.size = 10000;
        e.set_style(1, large);
    });
    const auto too_large = layout_document(overflow.snapshot(), fonts);
    require(!too_large.issues.empty() && lines(too_large).size() == 1, "Overflow did not terminate with diagnostics");
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 4, "Supply pinned font and both generated Latin-only subsets");
        std::ifstream input(argv[1], std::ios::binary);
        require(bool(input), "Cannot read test font");
        std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        std::ifstream subset(argv[2], std::ios::binary);
        require(bool(subset), "Cannot read Latin subset fixture");
        std::vector<std::uint8_t> subset_bytes{std::istreambuf_iterator<char>(subset), std::istreambuf_iterator<char>()};
        std::ifstream no_carets(argv[3], std::ios::binary);
        require(bool(no_carets), "Cannot read subset without carets");
        std::vector<std::uint8_t> no_carets_bytes{std::istreambuf_iterator<char>(no_carets), std::istreambuf_iterator<char>()};
        scenarios(FontFace(bytes), FontFace(subset_bytes), FontFace(no_carets_bytes));
        std::cout << "PASS headless paragraph flow, physical pages and canonical caret/selection geometry\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
