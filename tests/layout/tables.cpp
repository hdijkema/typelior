// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
}

// Real cell text measurement, row pagination, hit/selection, history and output
// use one canonical result. All font and artifact paths are explicit test inputs.
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Supply font and explicit artifact directory");
        std::ifstream input(argv[1], std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        const std::vector<FontBinding> fonts{{"Liberation Serif", false, false, {FontFace(bytes)}}};
        Document document;
        ObjectId id = 0;
        document.edit("Synthetic paginated table", [&](Edit& edit) {
            edit.set_page({7200, 4800, 480, 480, 480, 480});
            edit.insert({1, 0}, "Table before");
            id = edit.insert_table(body_story, 1, 12, 2);
            const auto cells = find_table(edit.state(), id).cells;
            for (std::size_t row = 0; row < 12; ++row) for (std::size_t column = 0; column < 2; ++column) {
                const auto paragraph = find_story(edit.state(), cells[row * 2 + column]).blocks.front().id;
                std::string text = "R" + std::to_string(row) + (column ? " right" : " left");
                if (!row && !column) text += " caf\xC3\xA9, alpha beta gamma delta epsilon zeta eta theta iota kappa lambda.";
                edit.insert({paragraph, 0}, text);
            }
            edit.append_paragraph("Table after");
        });
        const auto original = document.snapshot();
        const auto layout = layout_document(original, fonts);
        require(layout.pages.size() >= 2 && layout.issues.empty(), "Rows did not paginate cleanly");
        std::size_t cells = 0;
        std::vector<int> rows(12, -1);
        for (std::size_t page = 0; page < layout.pages.size(); ++page) {
            const auto& geometry = layout.pages[page];
            for (const auto& cell : geometry.cells) {
                ++cells;
                require(cell.left >= 480 && cell.top >= 480 && cell.left + cell.width <= 6720 && cell.top + cell.height <= 4320,
                    "Cell escaped the authored page content box");
                require(cell.width == 3120, "Equal-column width changed");
                if (rows[cell.row] < 0) rows[cell.row] = static_cast<int>(page);
                require(rows[cell.row] == static_cast<int>(page), "A row split across pages");
                const auto hit = hit_test(layout, page, cell.left + cell.padding, cell.top + cell.padding);
                require(paragraph_story(*original, hit.at.paragraph) == cell.story, "Hit in cell padding resolved to another column/story");
                for (const auto& line : geometry.lines) if (line.story == cell.story)
                    require(line.left >= cell.left + cell.padding && line.top >= cell.top + cell.padding &&
                        line.top + line.height <= cell.top + cell.height - cell.padding + .001, "Cell text escaped measured row height");
            }
        }
        require(cells == 24, "Cell geometry lost or duplicated cells");
        const auto& table = find_table(*original, id);
        const auto first = find_story(*original, table.cells.front()).blocks.front().id;
        const auto second = find_story(*original, table.cells[1]).blocks.front().id;
        const auto boxes = selection_boxes(layout, {{{first, 0}}, {{first, 2}}});
        require(!boxes.empty(), "Cell text has no selection geometry");
        bool rejected = false;
        try { (void)selection_boxes(layout, {{{first, 0}}, {{second, 2}}}); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Cross-cell text selection was silently flattened");
        document.edit("Resize first row by text", [&](Edit& edit) { edit.insert({first, 0}, "One\nTwo\nThree\n"); });
        const auto changed = layout_document(document.snapshot(), fonts);
        require(changed.pages.front().cells.front().height > layout.pages.front().cells.front().height, "Cell text did not grow row geometry");
        document.undo();
        const auto restored = layout_document(document.snapshot(), fonts);
        require(restored.pages.size() == layout.pages.size(), "Undo changed table page count");
        for (std::size_t page = 0; page < layout.pages.size(); ++page)
            require(restored.pages[page].cells == layout.pages[page].cells, "Undo did not restore exact cell geometry");
        document.edit("Insert column", [&](Edit& edit) { edit.insert_table_column(id, 1); });
        const auto wider = layout_document(document.snapshot(), fonts);
        std::size_t wider_cells = 0;
        for (const auto& page : wider.pages) for (const auto& cell : page.cells) {
            ++wider_cells;
            require(cell.width == 2080, "Inserted column did not recompute canonical equal widths");
        }
        require(wider_cells == 36 && find_paragraph(*document.snapshot(), second).text.starts_with("R0 right"),
            "Column growth lost original cell content/geometry");
        document.undo();
        const auto unexpanded = layout_document(document.snapshot(), fonts);
        for (std::size_t page = 0; page < layout.pages.size(); ++page)
            require(unexpanded.pages[page].cells == layout.pages[page].cells, "Column undo did not restore exact grid geometry");
        const auto directory = std::filesystem::path(argv[2]);
        std::filesystem::create_directories(directory);
        PageRenderer renderer;
        renderer.write_pdf(layout, directory / "tables.pdf");
        std::ofstream manifest(directory / "geometry.json");
        manifest << "{\"pages\":" << layout.pages.size() << ",\"width_pt\":360,\"height_pt\":240,\"cells\":[";
        bool comma = false;
        for (std::size_t page = 0; page < layout.pages.size(); ++page) {
            const auto raster = renderer.rasterize(layout, page, 0, 0, 480, 320, 96. / 1440);
            std::ofstream ppm(directory / ("direct-" + std::to_string(page + 1) + ".ppm"), std::ios::binary);
            ppm << "P6\n480 320\n255\n";
            ppm.write(reinterpret_cast<const char*>(raster.rgb.data()), static_cast<std::streamsize>(raster.rgb.size()));
            require(bool(ppm), "Cannot write direct table raster");
            for (const auto& cell : layout.pages[page].cells) {
                if (comma) manifest << ',';
                comma = true;
                manifest << '[' << page << ',' << cell.left / 20 << ',' << cell.top / 20 << ',' << cell.width / 20 << ',' << cell.height / 20 << ']';
            }
        }
        manifest << "]}\n"; require(bool(manifest), "Cannot write table geometry");
        document.edit("Unsupported oversized row", [&](Edit& edit) { edit.insert({first, 0}, std::string(150, '\n')); });
        rejected = false;
        try { (void)layout_document(document.snapshot(), fonts); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Oversized row was silently clipped instead of reporting unsupported splitting");
        std::cout << "PASS canonical table rows/cells, text flow, hits, undo and bitmap/PDF output\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
