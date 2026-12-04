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
    std::cout<<"PASS automatic/minimum/exact heights, nested clipping, input/ink and history\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
