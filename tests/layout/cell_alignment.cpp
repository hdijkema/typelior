// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
void pitch(Edit& e,ParagraphId id) {
    auto style=find_paragraph(e.state(),id).style; style.character.size=220; style.layout.line_spacing={LineSpacingRule::exact,264}; style.layout.widow_control=false; e.set_style(id,style);
}
// Check the physical fragment's inner box, excluding authored paragraph spacing.
void aligned(const LayoutResult& out,StoryId owner,CellVerticalAlignment alignment,double before=0,double after=0) {
    bool ink=false;
    for(std::size_t page=0;page<out.pages.size();++page) for(const auto& cell:out.pages[page].cells) if(cell.story==owner) {
        double top=1e20,bottom=-1e20;
        for(const auto& line:out.pages[page].lines) if(line.story==owner && !line.runs.empty()) { top=std::min(top,line.top); bottom=std::max(bottom,line.top+line.height); }
        if(bottom<top) continue;
        ink=true; const auto& margins=find_story(*out.document,owner).margins;
        const auto above=top-before-cell.top-margins.top,below=cell.top+cell.height-margins.bottom-bottom-after;
        require(above>=-.001 && below>=-.001,"Aligned fragment escaped its inner cell box");
        if(alignment==CellVerticalAlignment::center) require(std::abs(above-below)<.001,"Cell content not centered in its physical fragment");
        if(alignment==CellVerticalAlignment::bottom) require(std::abs(below)<.001,"Cell content not at bottom of its physical fragment");
    }
    require(ink,"Aligned source disappeared");
}
}
// Same semantic alignment cases as the synthetic Word oracle; no font/raster
// identity or whole-table pagination parity is inferred from this comparison.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifacts"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer;
    for(bool span:{false,true}) for(auto alignment:{CellVerticalAlignment::center,CellVerticalAlignment::bottom}) {
        Document d; ObjectId id=0; StoryId owner=0; ParagraphId marker=0;
        const auto name=std::string(span ? "span-" : "row-")+(alignment==CellVerticalAlignment::center ? "center" : "bottom");
        d.edit("Aligned continuation fixture",[&](Edit& e) {
            e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,0,span ? 8 : 1,2);
            if(span) {
                owner=e.merge_table_cells(id,{0,0,8,1});
                while(find_story(e.state(),owner).blocks.size()>1) e.join_paragraphs(find_story(e.state(),owner).blocks[0].id,find_story(e.state(),owner).blocks[1].id);
                for(std::size_t row=0;row<8;++row) {
                    e.set_table_row_height(id,row,{RowHeightRule::minimum,900,true}); const auto other=table_cell_at(find_table(e.state(),id),row,1); const auto paragraph=find_story(e.state(),other).blocks.front().id;
                    e.insert({paragraph,0},"Right"+std::to_string(row)); pitch(e,paragraph); e.set_cell_vertical_alignment(other,alignment);
                }
            } else {
                e.set_table_row_height(id,0,{RowHeightRule::automatic,0,true}); owner=table_cell_at(find_table(e.state(),id),0,1);
                const auto p=find_story(e.state(),table_cell_at(find_table(e.state(),id),0,0)).blocks.front().id;
                std::string text; for(int n=0;n<40;++n) { if(n) text+="\n"; text+="Long"+std::to_string(n); } e.insert({p,0},text); pitch(e,p);
            }
            marker=find_story(e.state(),owner).blocks.front().id; e.insert({marker,0},"Marker-"+name); pitch(e,marker); e.set_cell_vertical_alignment(owner,alignment);
        });
        const auto source=d.snapshot(); const auto out=layout_document(source,fonts); require(out.pages.size()>1 && out.issues.empty() && d.snapshot()==source,"Aligned cell failed continuation or changed source");
        aligned(out,owner,alignment); std::size_t count=0;
        for(std::size_t page=0;page<out.pages.size();++page) for(const auto& line:out.pages[page].lines) if(line.paragraph==marker && !line.runs.empty()) {
            ++count; require(page==0,"Aligned marker was deferred to a different source occurrence"); const auto point=line_point(line,line.carets[0].x+1,line.top+line.height/2); const auto hit=hit_test(out,page,point.x,point.y); require(hit.at.paragraph==marker,"Aligned marker hit lost source identity");
        }
        require(count==1,"Aligned marker ink was repeated on later fragments");
        renderer.write_pdf(out,directory/(name+".pdf"));
        const auto raster=renderer.rasterize(out,0,0,0,480,280,96./1440); std::ofstream ppm(directory/(name+".ppm"),std::ios::binary); ppm<<"P6\n480 280\n255\n"; ppm.write(reinterpret_cast<const char*>(raster.rgb.data()),static_cast<std::streamsize>(raster.rgb.size()));
        d.edit("Intact alignment control",[&](Edit& e) { e.set_page({7200,24000,300,300,300,300}); }); aligned(layout_document(d.snapshot(),fonts),owner,alignment); d.undo();
        if(!span) {
            d.edit("Aligned long primary",[&](Edit& e) { e.set_cell_vertical_alignment(table_cell_at(find_table(e.state(),id),0,0),alignment); }); aligned(layout_document(d.snapshot(),fonts),table_cell_at(find_table(*d.snapshot(),id),0,0),alignment); d.undo();
            d.edit("Authored spacing",[&](Edit& e) { auto style=find_paragraph(e.state(),marker).style; style.layout.space_before=180; style.layout.space_after=120; e.set_style(marker,style); });
            aligned(layout_document(d.snapshot(),fonts),owner,alignment,180,120); d.undo();
            d.edit("Aligned nested flow",[&](Edit& e) {
                const auto child=e.insert_table(owner,1,18,1); e.set_table_header_rows(child,1);
                for(std::size_t row=0;row<18;++row) { e.set_table_row_height(child,row,{RowHeightRule::exact,500}); e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),child),row,0)).blocks.front().id,0},"Nested"+std::to_string(row)); }
            });
            const auto nested=layout_document(d.snapshot(),fonts);
            for(std::size_t page=0;page<nested.pages.size();++page) for(const auto& box:nested.pages[page].cells) if(box.table!=id) {
                require(box.top>=300 && box.top+box.height<=3900+.001,"Shifted nested cell escaped page");
                for(const auto& line:nested.pages[page].lines) if(line.story==box.story) { const auto hit=hit_test(nested,page,line.carets[0].x+1,line.top+line.height/2); require(hit.at.paragraph==line.paragraph,"Shifted nested hit lost source"); }
            }
            renderer.write_pdf(nested,directory/(name+"-nested.pdf")); d.undo();
            d.edit("Guard rotated outer flow",[&](Edit& e) { e.set_cell_text_direction(owner,CellTextDirection::clockwise); }); bool failed=false;
            try { (void)layout_document(d.snapshot(),fonts); } catch(const std::invalid_argument&) { failed=true; } require(failed,"Unsupported rotated outer continuation was silently accepted"); d.undo();
        }
        const auto restored=layout_document(d.snapshot(),fonts); aligned(restored,owner,alignment);
        require(restored.pages[0].cells==out.pages[0].cells,"Alignment Undo lost exact fragment frames");
        const auto original_line=std::find_if(out.pages[0].lines.begin(),out.pages[0].lines.end(),[&](const auto& line) { return line.paragraph==marker; });
        const auto restored_line=std::find_if(restored.pages[0].lines.begin(),restored.pages[0].lines.end(),[&](const auto& line) { return line.paragraph==marker; });
        require(original_line!=out.pages[0].lines.end() && restored_line!=restored.pages[0].lines.end() && original_line->top==restored_line->top && original_line->baseline==restored_line->baseline,"Alignment Undo lost the exact source line position");
    }
    std::cout<<"PASS center/bottom physical-fragment alignment, one source occurrence, authored gaps, nested geometry/hits and Undo\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
