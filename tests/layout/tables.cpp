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
        Document nested;
        ObjectId outer_id = 0, inner_id = 0;
        nested.edit("Nested table output", [&](Edit& edit) {
            edit.set_page({7200, 4800, 480, 480, 480, 480}); edit.insert({1, 0}, "Nested table");
            outer_id = edit.insert_table(body_story, 1, 1, 2);
            const auto outer = find_table(edit.state(), outer_id);
            const auto first = find_story(edit.state(), outer.cells[0]).blocks.front().id;
            edit.insert({first, 0}, "Outer before"); edit.append_paragraph(outer.cells[0], "Outer after");
            const auto sibling = find_story(edit.state(), outer.cells[1]).blocks.front().id;
            edit.insert({sibling, 0}, "Outer right");
            inner_id = edit.insert_table(outer.cells[0], 1, 1, 2);
            const auto inner = find_table(edit.state(), inner_id);
            for (std::size_t column = 0; column < 2; ++column)
                edit.insert({find_story(edit.state(), inner.cells[column]).blocks.front().id, 0}, column ? "Inside right" : "Inside left");
        });
        const auto nest = layout_document(nested.snapshot(), fonts);
        require(nest.pages.size() == 1 && nest.pages[0].cells.size() == 4 && nest.issues.empty(), "Nested table flow lost cells or overflowed");
        const auto parent = nest.pages[0].cells.front();
        std::ofstream nested_manifest(directory / "nested.json"); nested_manifest << "{\"cells\":[";
        bool nested_comma = false;
        for (const auto& cell : nest.pages[0].cells) {
            if (cell.table == inner_id) {
                require(cell.left >= parent.left + parent.padding && cell.left + cell.width <= parent.left + parent.width - parent.padding + .001 &&
                    cell.top >= parent.top + parent.padding && cell.top + cell.height <= parent.top + parent.height - parent.padding + .001,
                    "Nested geometry escaped the parent content box");
                const auto hit = hit_test(nest, 0, cell.left + cell.padding, cell.top + cell.padding);
                require(paragraph_story(*nested.snapshot(), hit.at.paragraph) == cell.story, "Outer cell stole an inner hit");
            }
            if (nested_comma) nested_manifest << ',';
            nested_comma = true;
            nested_manifest << '[' << cell.left / 20 << ',' << cell.top / 20 << ',' << cell.width / 20 << ',' << cell.height / 20 << ']';
        }
        nested_manifest << "]}\n"; require(bool(nested_manifest), "Cannot write nested geometry");
        renderer.write_pdf(nest, directory / "nested.pdf");
        const auto nested_rgb = renderer.rasterize(nest, 0, 0, 0, 480, 320, 96. / 1440);
        std::ofstream nested_ppm(directory / "nested-direct.ppm", std::ios::binary); nested_ppm << "P6\n480 320\n255\n";
        nested_ppm.write(reinterpret_cast<const char*>(nested_rgb.rgb.data()), static_cast<std::streamsize>(nested_rgb.rgb.size()));
        require(bool(nested_ppm), "Cannot write nested raster");
        Document sized;
        ObjectId sized_id=0,nested_id=0;
        sized.edit("Preferred column fixture",[&](Edit& edit) {
            edit.set_page({7200,4800,480,480,480,480});
            sized_id=edit.insert_table(body_story,1,2,2);
            edit.set_table_column_widths(sized_id,{1560,4680});
            const auto owners=find_table(edit.state(),sized_id).cells;
            edit.insert({find_story(edit.state(),owners[0]).blocks.front().id,0},"Narrow");
            edit.insert({find_story(edit.state(),owners[1]).blocks.front().id,0},"Wide column");
            nested_id=edit.insert_table(owners[0],1,1,2);
            edit.set_table_column_widths(nested_id,{600,1800});
            for(const auto story:find_table(edit.state(),nested_id).cells)
                edit.insert({find_story(edit.state(),story).blocks.front().id,0},"N");
        });
        const auto sized_layout=layout_document(sized.snapshot(),fonts);
        for(const auto& cell:sized_layout.pages[0].cells) {
            if(cell.table==sized_id) require(std::abs(cell.width-(cell.column ? 4680 : 1560))<.001,"Preferred width did not reach actual cell geometry");
            if(cell.table==nested_id) require(std::abs(cell.width-(cell.column ? 1008 : 336))<.001,"Nested preferred width did not fit its parent");
            require(paragraph_story(*sized.snapshot(),hit_test(sized_layout,0,cell.left+cell.padding,cell.top+cell.padding).at.paragraph)==cell.story,
                "Preferred cell width disagrees with hit testing");
        }
        renderer.write_pdf(sized_layout,directory/"widths.pdf");
        const auto sized_rgb=renderer.rasterize(sized_layout,0,0,0,480,320,96./1440);
        std::ofstream sized_ppm(directory/"widths-direct.ppm",std::ios::binary); sized_ppm<<"P6\n480 320\n255\n";
        sized_ppm.write(reinterpret_cast<const char*>(sized_rgb.rgb.data()),static_cast<std::streamsize>(sized_rgb.rgb.size()));
        std::ofstream sized_manifest(directory/"widths-geometry.json"); sized_manifest<<"[";
        bool sized_comma=false;
        for(const auto& cell:sized_layout.pages[0].cells) {
            if(sized_comma) sized_manifest<<','; sized_comma=true;
            sized_manifest<<'['<<cell.left/20<<','<<cell.top/20<<','<<cell.width/20<<','<<cell.height/20<<']';
        }
        sized_manifest<<"]"; require(bool(sized_ppm) && bool(sized_manifest),"Cannot write preferred-width proof");
        sized.edit("Nested minimum constraint",[&](Edit& edit) { edit.set_table_column_widths(sized_id,{400,5840}); });
        const auto constrained=layout_document(sized.snapshot(),fonts);
        require(std::abs(constrained.pages[0].cells[0].width-650)<.001 && table_column_minimums(*sized.snapshot(),sized_id)[0]==650,
            "Containing column ignored structural nested minima");
        sized.undo();
        require(layout_document(sized.snapshot(),fonts).pages[0].cells==sized_layout.pages[0].cells,"Width Undo lost nested cell geometry");
        for(const auto align:{TableAlignment::left,TableAlignment::center,TableAlignment::right}) {
            sized.edit("Table placement",[&](Edit& edit) {
                edit.set_table_column_widths(sized_id,{1000,2000});
                TableProperties p; p.alignment=align; p.left_indent=360; edit.set_table_properties(sized_id,p);
            });
            const auto placed=layout_document(sized.snapshot(),fonts);
            const auto expected=align==TableAlignment::left ? 840. : align==TableAlignment::center ? 2100. : 3720.;
            require(std::abs(placed.pages[0].cells[0].left-expected)<.001,"Table properties did not reach actual physical placement");
            sized.undo();
        }
        Document spanning; ObjectId spanning_id=0;
        spanning.edit("Span geometry",[&](Edit& edit) {
            edit.set_page({7200,4800,480,480,480,480}); spanning_id=edit.insert_table(body_story,1,3,3);
            edit.set_table_column_widths(spanning_id,{1000,2000,3000});
            const auto owners=find_table(edit.state(),spanning_id).cells;
            for(std::size_t n=0;n<owners.size();++n) edit.insert({find_story(edit.state(),owners[n]).blocks.front().id,0},"Span"+std::to_string(n));
            edit.merge_table_cells(spanning_id,{0,0,2,2});
        });
        const auto spanning_layout=layout_document(spanning.snapshot(),fonts);
        require(spanning_layout.pages.size()==1 && spanning_layout.pages[0].cells.size()==6,"Spanning layout duplicated/lost owner geometry");
        const auto& merged=spanning_layout.pages[0].cells[0];
        require(merged.rows==2 && merged.columns==2 && merged.width==3000,"Merged geometry ignored span columns");
        for(const auto& line:spanning_layout.pages[0].lines) if(line.story==merged.story)
            require(line.top>=merged.top+merged.padding && line.top+line.height<=merged.top+merged.height-merged.padding+.001,"Merged content escaped row-span height");
        const auto merged_hit=hit_test(spanning_layout,0,merged.left+merged.width-merged.padding,merged.top+merged.height-merged.padding);
        require(paragraph_story(*spanning.snapshot(),merged_hit.at.paragraph)==merged.story,"Covered grid area did not hit merged owner");
        renderer.write_pdf(spanning_layout,directory/"spans.pdf");
        const auto span_rgb=renderer.rasterize(spanning_layout,0,0,0,480,320,96./1440);
        std::ofstream span_ppm(directory/"spans-direct.ppm",std::ios::binary); span_ppm<<"P6\n480 320\n255\n";
        span_ppm.write(reinterpret_cast<const char*>(span_rgb.rgb.data()),static_cast<std::streamsize>(span_rgb.rgb.size()));
        std::ofstream span_manifest(directory/"spans.json"); span_manifest<<"[";
        bool span_comma=false; for(const auto& cell:spanning_layout.pages[0].cells) {
            if(span_comma) span_manifest<<','; span_comma=true;
            span_manifest<<'['<<cell.left/20<<','<<cell.top/20<<','<<cell.width/20<<','<<cell.height/20<<']';
        }
        span_manifest<<"]\n";
        spanning.edit("Split layout",[&](Edit& edit) { edit.split_table_cell(spanning_id,merged.story,2,2); });
        require(layout_document(spanning.snapshot(),fonts).pages[0].cells.size()==9,"Split geometry did not return separate owners");
        spanning.undo(); require(layout_document(spanning.snapshot(),fonts).pages[0].cells==spanning_layout.pages[0].cells,"Span Undo did not restore exact geometry");
        Document topology; ObjectId topology_id=0,lower_table=0;
        topology.edit("Horizontal spans for split reference",[&](Edit& edit) {
            edit.set_page({7200,4800,480,480,480,480}); topology_id=edit.insert_table(body_story,1,3,3);
            edit.set_table_column_widths(topology_id,{1000,2000,3000});
            const auto owners=find_table(edit.state(),topology_id).cells;
            for(std::size_t n=0;n<owners.size();++n) edit.insert({find_story(edit.state(),owners[n]).blocks.front().id,0},"Span"+std::to_string(n));
            edit.merge_table_cells(topology_id,{0,0,1,2}); edit.merge_table_cells(topology_id,{1,0,1,2});
        });
        const auto topology_layout=layout_document(topology.snapshot(),fonts);
        topology.edit("Split table layout",[&](Edit& edit) { lower_table=edit.split_table(topology_id,2); });
        const auto split_table_layout=layout_document(topology.snapshot(),fonts);
        require(split_table_layout.pages.size()==1 && split_table_layout.pages[0].cells.size()==7,"Table split duplicated/lost cell geometry");
        for(const auto& cell:split_table_layout.pages[0].cells) {
            require(cell.width==topology_layout.pages[0].cells[&cell-split_table_layout.pages[0].cells.data()].width,"Table split changed physical widths");
            const auto hit=hit_test(split_table_layout,0,cell.left+cell.padding,cell.top+cell.padding);
            require(paragraph_story(*topology.snapshot(),hit.at.paragraph)==cell.story,"Split table hit resolved wrong story");
        }
        require(split_table_layout.pages[0].cells.back().table==lower_table,"Lower table geometry retained old table identity");
        std::ofstream topology_manifest(directory/"topology.json");
        topology_manifest<<"{\"split_rows\":["<<find_table(*topology.snapshot(),topology_id).rows<<','<<find_table(*topology.snapshot(),lower_table).rows
            <<"],\"unique_owners\":"<<split_table_layout.pages[0].cells.size()<<",\"merged_width_twips\":"<<split_table_layout.pages[0].cells.front().width<<",\"grid_twips\":[";
        const auto& topology_widths=find_table(*topology.snapshot(),topology_id).column_widths;
        for(std::size_t c=0;c<topology_widths.size();++c) { if(c) topology_manifest<<','; topology_manifest<<topology_widths[c]; }
        topology_manifest<<"],\"split_first_row_widths\":[";
        bool table_comma=false;
        for(auto table_id:{topology_id,lower_table}) {
            if(table_comma) topology_manifest<<','; table_comma=true; topology_manifest<<'['; bool width_comma=false;
            for(const auto& cell:split_table_layout.pages[0].cells) if(cell.table==table_id && cell.row==0) {
                if(width_comma) topology_manifest<<','; width_comma=true; topology_manifest<<cell.width;
            }
            topology_manifest<<']';
        }
        topology_manifest<<"]}\n";
        renderer.write_pdf(split_table_layout,directory/"split-table.pdf");
        topology.edit("Join table layout",[&](Edit& edit) { edit.join_tables(topology_id); });
        const auto joined_table_layout=layout_document(topology.snapshot(),fonts);
        require(joined_table_layout.pages[0].cells==topology_layout.pages[0].cells,"Join did not recover original cell geometry");
        renderer.write_pdf(joined_table_layout,directory/"joined-table.pdf");
        topology.undo(); require(layout_document(topology.snapshot(),fonts).pages[0].cells==split_table_layout.pages[0].cells,"Join Undo lost split geometry");
        topology.undo(); require(layout_document(topology.snapshot(),fonts).pages[0].cells==topology_layout.pages[0].cells,"Split Undo lost original geometry");
        Document refinement; ObjectId refinement_id=0;
        refinement.edit("Refinement geometry",[&](Edit& edit) { edit.set_page({7200,4800,480,480,480,480}); refinement_id=edit.insert_table(body_story,1,1,2); });
        const auto base=layout_document(refinement.snapshot(),fonts); const auto other=base.pages[0].cells[1];
        refinement.edit("Refine",[&](Edit& edit) { edit.split_table_cell(refinement_id,base.pages[0].cells[0].story,1,3); });
        const auto refined_layout=layout_document(refinement.snapshot(),fonts);
        const auto found=std::find_if(refined_layout.pages[0].cells.begin(),refined_layout.pages[0].cells.end(),[&](const auto& cell) { return cell.story==other.story; });
        require(found!=refined_layout.pages[0].cells.end() && found->width==other.width && found->left==other.left,"Refinement changed an unrelated cell's physical extent");
        Document aligned; ObjectId aligned_id=0;
        aligned.edit("Vertical alignment fixture",[&](Edit& edit) {
            edit.set_page({10000,6000,480,480,480,480}); aligned_id=edit.insert_table(body_story,1,1,4);
            const auto owners=find_table(edit.state(),aligned_id).cells;
            const char* labels[]{"AlignTop","AlignMiddle","AlignBottom","Tall0\nTall1\nTall2\nTall3"};
            for(std::size_t n=0;n<4;++n) edit.insert({find_story(edit.state(),owners[n]).blocks.front().id,0},labels[n]);
        });
        const auto align_cells=find_table(*aligned.snapshot(),aligned_id).cells;
        const auto at_top=layout_document(aligned.snapshot(),fonts);
        aligned.edit("Middle and bottom",[&](Edit& edit) {
            edit.set_cell_vertical_alignment(align_cells[1],CellVerticalAlignment::center);
            edit.set_cell_vertical_alignment(align_cells[2],CellVerticalAlignment::bottom);
        });
        const auto positioned=layout_document(aligned.snapshot(),fonts);
        require(positioned.pages[0].cells==at_top.pages[0].cells,"Alignment changed cell borders/row height");
        std::vector<double> vertical_positions;
        for(std::size_t n=0;n<3;++n) {
            const auto line=std::find_if(positioned.pages[0].lines.begin(),positioned.pages[0].lines.end(),[&](const auto& value) { return value.story==align_cells[n]; });
            require(line!=positioned.pages[0].lines.end(),"Aligned content has no line geometry"); vertical_positions.push_back(line->top);
            const auto& cell=positioned.pages[0].cells[n];
            const auto hit=hit_test(positioned,0,line->left,line->top+line->height/2);
            require(hit.at.paragraph==line->paragraph,"Aligned hit/caret points to another cell");
            const auto selection=selection_boxes(positioned,{{{line->paragraph,0}},{{line->paragraph,3}}});
            require(!selection.empty() && std::abs(selection.front().y-line->top)<.001,"Selection did not follow aligned text");
            require(line->top>=cell.top+cell.padding && line->top+line->height<=cell.top+cell.height-cell.padding+.001,"Vertical alignment escaped inner cell box");
        }
        require(vertical_positions[0]<vertical_positions[1] && vertical_positions[1]<vertical_positions[2] && std::abs(vertical_positions[1]*2-vertical_positions[0]-vertical_positions[2])<.001,"Top/middle/bottom offsets are not centered within free space");
        renderer.write_pdf(positioned,directory/"cell-alignment.pdf");
        std::ofstream align_manifest(directory/"cell-alignment.json");
        align_manifest<<"["<<vertical_positions[0]<<','<<vertical_positions[1]<<','<<vertical_positions[2]<<"]\n";
        aligned.undo(); require(layout_document(aligned.snapshot(),fonts).pages[0].lines[1].top==at_top.pages[0].lines[1].top,"Alignment Undo lost original line geometry");
        // A nested grid moves with its containing flow while its own cell alignment
        // remains independent. A tall sibling supplies the outer free space.
        Document nested_alignment; ObjectId outer_alignment=0,inner_alignment=0;
        nested_alignment.edit("Nested alignment",[&](Edit& edit) {
            outer_alignment=edit.insert_table(body_story,1,1,2);
            const auto owners=find_table(edit.state(),outer_alignment).cells;
            inner_alignment=edit.insert_table(owners[0],0,1,1);
            const auto child=find_table(edit.state(),inner_alignment).cells[0];
            edit.insert({find_story(edit.state(),child).blocks.front().id,0},"Nested align");
            edit.insert({find_story(edit.state(),owners[1]).blocks.front().id,0},"A\nB\nC\nD\nE\nF");
        });
        const auto nested_before=layout_document(nested_alignment.snapshot(),fonts);
        const auto nested_owner=find_table(*nested_alignment.snapshot(),outer_alignment).cells[0];
        nested_alignment.edit("Bottom outer",[&](Edit& edit) { edit.set_cell_vertical_alignment(nested_owner,CellVerticalAlignment::bottom); });
        const auto nested_after=layout_document(nested_alignment.snapshot(),fonts);
        require(nested_after.pages[0].cells[0]==nested_before.pages[0].cells[0] && nested_after.pages[0].cells[1].top>nested_before.pages[0].cells[1].top,"Nested rectangles did not move with aligned parent content");
        const auto nested_story=find_table(*nested_alignment.snapshot(),inner_alignment).cells[0];
        const auto before_line=std::find_if(nested_before.pages[0].lines.begin(),nested_before.pages[0].lines.end(),[&](const auto& line) { return line.story==nested_story; });
        const auto after_line=std::find_if(nested_after.pages[0].lines.begin(),nested_after.pages[0].lines.end(),[&](const auto& line) { return line.story==nested_story; });
        require(std::abs((after_line->top-before_line->top)-(nested_after.pages[0].cells[1].top-nested_before.pages[0].cells[1].top))<.001,"Nested text and borders acquired different vertical offsets");
        spanning.edit("Free space in a vertical span",[&](Edit& edit) {
            const auto neighbor=table_cell_at(find_table(edit.state(),spanning_id),0,2);
            const auto p=find_story(edit.state(),neighbor).blocks.front().id;
            edit.insert({p,0},"A\nB\nC\nD\n");
        });
        const auto span_top=layout_document(spanning.snapshot(),fonts);
        spanning.edit("Bottom spanning owner",[&](Edit& edit) { edit.set_cell_vertical_alignment(merged.story,CellVerticalAlignment::bottom); });
        const auto span_bottom=layout_document(spanning.snapshot(),fonts);
        require(span_top.pages[0].cells==span_bottom.pages[0].cells,"Span alignment changed shared row geometry");
        const auto span_first=std::find_if(span_top.pages[0].lines.begin(),span_top.pages[0].lines.end(),[&](const auto& line) { return line.story==merged.story; });
        const auto span_last=std::find_if(span_bottom.pages[0].lines.begin(),span_bottom.pages[0].lines.end(),[&](const auto& line) { return line.story==merged.story; });
        require(span_last->top>span_first->top,"Vertical span did not use its combined free height");
        Document deep;
        deep.edit("Excessive raw topology depth", [](Edit& edit) {
            edit.set_page({30000, 30000, 480, 480, 480, 480});
            auto story = body_story;
            for (int i = 0; i < 17; ++i) {
                const auto table = edit.insert_table(story, 0, 1, 1);
                story = find_table(edit.state(), table).cells.front();
            }
        });
        bool depth_rejected = false;
        try { (void)layout_document(deep.snapshot(), fonts); }
        catch (const std::invalid_argument& error) { depth_rejected = std::string_view(error.what()).find("16 levels") != std::string_view::npos; }
        require(depth_rejected, "Raw nested topology bypassed the layout depth limit");
        document.edit("Unsupported oversized row", [&](Edit& edit) { edit.insert({first, 0}, std::string(150, '\n')); });
        rejected = false;
        try { (void)layout_document(document.snapshot(), fonts); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Oversized row was silently clipped instead of reporting unsupported splitting");
        std::cout << "PASS canonical table rows/cells, text flow, hits, undo and bitmap/PDF output\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
