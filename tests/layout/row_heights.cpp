// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace { void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); } }
// Exact rows retain content and clip descendants consistently for paint and input.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory");
    std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    Document d; ObjectId id=0,nested=0; ParagraphId hidden=0;
    d.edit("Row height fixture",[&](Edit& e) {
        e.set_page({7200,7200,480,480,480,480}); id=e.insert_table(body_story,1,2,2);
        const auto cells=find_table(e.state(),id).cells;
        e.insert({find_story(e.state(),cells[0]).blocks.front().id,0},"Minimum");
        e.insert({find_story(e.state(),cells[2]).blocks.front().id,0},"ExactRow\nHidden1\nHidden2\nHidden3");
        nested=e.insert_table(cells[3],0,3,1);
        const auto children=find_table(e.state(),nested).cells;
        for(std::size_t n=0;n<3;++n) { const auto p=find_story(e.state(),children[n]).blocks.front().id; e.insert({p,0},"Nested"+std::to_string(n)); if(n==2) hidden=p; }
        e.append_paragraph("AfterRows");
    });
    const auto automatic=layout_document(d.snapshot(),fonts);
    d.edit("Authored heights",[&](Edit& e) { e.set_table_row_height(id,0,{RowHeightRule::minimum,1440}); e.set_table_row_height(id,1,{RowHeightRule::exact,720}); });
    const auto fixed=d.snapshot(); const auto out=layout_document(fixed,fonts);
    require(out.pages.size()==1 && !out.issues.empty(),"Exact overflow has no explicit layout issue");
    const auto& cells=out.pages[0].cells;
    require(cells[0].height==1440 && cells[2].height==720,"Minimum/exact row geometry incorrect");
    const auto outer=cells[3]; bool clipped_nested=false,hidden_line=false;
    for(const auto& cell:cells) if(cell.table==nested) {
        const auto visible=visible_vertical_bounds(cell);
        require(visible.top>=outer.top && visible.bottom<=outer.top+outer.height,"Nested border escaped exact ancestor");
        clipped_nested|=bool(cell.vertical_clip);
    }
    for(const auto& line:out.pages[0].lines) if(line.paragraph==hidden) {
        const auto v=visible_vertical_bounds(line); require(v.top==v.bottom,"Fully hidden nested line remains visible"); hidden_line=true;
    }
    require(clipped_nested && hidden_line && find_paragraph(*fixed,hidden).text=="Nested2","Exact row removed content or failed to clip nested geometry");
    require(selection_boxes(out,{{{hidden,0}},{{hidden,7}}}).empty(),"Hidden text has an out-of-cell selection overlay");
    PageRenderer renderer;
    for(const auto& line:out.pages[0].lines) if(line.paragraph==hidden) require(!renderer.ink_bounds(line),"Hidden nested ink still damages pixels");
    const auto hit=hit_test(out,0,outer.left+outer.width/2,outer.top+outer.height+100);
    require(hit.at.paragraph!=hidden,"Hit below exact row selected hidden nested text");
    const auto dir=std::filesystem::path(argv[2]); std::filesystem::create_directories(dir);
    renderer.write_pdf(out,dir/"row-heights.pdf");
    const auto rgb=renderer.rasterize(out,0,0,0,480,480,96./1440);
    std::ofstream ppm(dir/"row-heights.ppm",std::ios::binary); ppm<<"P6\n480 480\n255\n";
    ppm.write(reinterpret_cast<const char*>(rgb.rgb.data()),static_cast<std::streamsize>(rgb.rgb.size()));
    std::ofstream manifest(dir/"geometry.json"); manifest<<"["<<outer.left<<','<<outer.top+outer.height<<','<<outer.width<<"]\n";
    d.undo(); require(layout_document(d.snapshot(),fonts).pages[0].cells==automatic.pages[0].cells,"Height Undo lost automatic geometry");
    d.redo();
    // Minimum grows for content, exact does not; a flexible span row absorbs the deficit.
    d.edit("Minimum grows",[&](Edit& e) { e.set_table_row_height(id,1,{RowHeightRule::minimum,720}); });
    const auto grown=layout_document(d.snapshot(),fonts); require(grown.pages[0].cells[2].height>720 && grown.issues.empty(),"Minimum did not grow for nested content");
    d.edit("Mixed spanning rows",[&](Edit& e) { e.merge_table_cells(id,{0,0,2,1}); e.set_table_row_height(id,0,{RowHeightRule::exact,300}); e.set_table_row_height(id,1,{}); });
    const auto span=layout_document(d.snapshot(),fonts);
    const auto row0=std::find_if(span.pages[0].cells.begin(),span.pages[0].cells.end(),[&](const auto& c) { return c.table==id && c.row==0 && c.column==1; });
    require(row0!=span.pages[0].cells.end() && row0->height==300,"Span deficit enlarged an exact row");
    Document sizing; ObjectId sizing_id=0;
    sizing.edit("Percent and margins",[&](Edit& edit) {
        edit.set_page({7200,7200,480,480,480,480}); sizing_id=edit.insert_table(body_story,1,1,2);
        const auto owners=find_table(edit.state(),sizing_id).cells;
        edit.insert({find_story(edit.state(),owners[0]).blocks.front().id,0},"Short");
        edit.insert({find_story(edit.state(),owners[1]).blocks.front().id,0},"A longer column needs more width");
        edit.set_cell_margins(owners[0],{300,120,180,240});
        auto props=find_table(edit.state(),sizing_id).properties; props.relative_width=5000; props.right_to_left=true; edit.set_table_properties(sizing_id,props);
    });
    const auto sized=layout_document(sizing.snapshot(),fonts); const auto& grid=sized.pages[0].cells;
    require(grid.size()==2 && std::abs(grid[0].width+grid[1].width-3120)<.01 && grid[0].left>grid[1].left,"Percent/RTL column geometry incorrect");
    const auto first_line=std::find_if(sized.pages[0].lines.begin(),sized.pages[0].lines.end(),[&](const auto& line) { return line.story==grid[0].story; });
    require(first_line!=sized.pages[0].lines.end() && first_line->left==grid[0].left+240 && first_line->top==grid[0].top+300,"Cell margins did not reach line geometry");
    const auto widths=table_content_widths(*sizing.snapshot(),sizing_id,6240,fonts);
    require(widths.size()==2 && widths[1]>widths[0] && widths[0]>360,"Intrinsic fit did not use text/padding");
    const auto resolved=table_row_heights(sized,sizing_id); require(resolved.size()==1 && resolved[0]==grid[0].height,"Logical row query missed resolved geometry");
    const auto span_heights=table_row_heights(span,id); require(span_heights.size()==2 && span_heights[0]==300,"Logical row query lost a span-covered row");
    sizing.edit("Grow parent",[&](Edit& edit) { edit.set_page({10000,7200,480,480,480,480}); });
    const auto grown_width=layout_document(sizing.snapshot(),fonts);
    require(std::abs(grown_width.pages[0].cells[0].width+grown_width.pages[0].cells[1].width-4520)<.01,"Percent width did not follow parent resize");
    Document appearance; ObjectId styled_id=0;
    appearance.edit("Shared border and fill fixture",[&](Edit& edit) {
        edit.set_page({7200,7200,480,480,480,480}); styled_id=edit.insert_table(body_story,0,2,2);
        auto props=find_table(edit.state(),styled_id).properties; props.style=TableStyle::blue; props.header_row=true; props.banded_rows=true; edit.set_table_properties(styled_id,props);
        for(std::size_t row=0;row<2;++row) edit.set_table_row_height(styled_id,row,{RowHeightRule::exact,1440});
        const auto owners=find_table(edit.state(),styled_id).cells;
        edit.set_cell_shading(owners[0],{0xffeecc,0x336699,ShadingPattern::percent_25});
        edit.format_table_borders(styled_id,{0,0,2,2},BorderScope::outside,CellBorder{BorderLine::double_line,20,0x336699});
    });
    const auto styled_layout=layout_document(appearance.snapshot(),fonts);
    require(styled_layout.pages[0].borders.size()==12,"Shared edges were drawn twice");
    require(styled_layout.pages[0].cells[0].shading.background==0xffeecc && styled_layout.pages[0].cells[1].shading.background==0xd9e8fb && styled_layout.pages[0].cells[2].shading.background==0xeef5fc,"Cell override/table preset resolution changed");
    renderer.write_pdf(styled_layout,dir/"table-appearance.pdf");
    const auto styled_rgb=renderer.rasterize(styled_layout,0,0,0,480,480,96./1440);
    std::ofstream paint(dir/"table-appearance.ppm",std::ios::binary); paint<<"P6\n480 480\n255\n"; paint.write(reinterpret_cast<const char*>(styled_rgb.rgb.data()),static_cast<std::streamsize>(styled_rgb.rgb.size()));
    appearance.edit("Merge hides internal shared edges",[&](Edit& edit) { edit.merge_table_cells(styled_id,{0,0,2,2}); });
    const auto merged_layout=layout_document(appearance.snapshot(),fonts);
    require(merged_layout.pages[0].borders.size()==8 && merged_layout.pages[0].cells.size()==1,"Merged cell painted hidden inner borders");
    appearance.undo(); require(layout_document(appearance.snapshot(),fonts).pages[0].borders==styled_layout.pages[0].borders,"Appearance geometry changed across Undo");
    std::cout<<"PASS automatic/minimum/exact heights, nested clipping, input/ink and history\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
