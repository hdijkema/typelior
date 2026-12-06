// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
std::string text(const char* label,int count) {
    std::string result; for(int n=0;n<count;++n) { if(n) result+="\n"; result+=label+std::to_string(n)+" caf\xc3\xa9"; } return result;
}
}
// One tall logical row inside a connected span retains its identity through many
// physical parts. Measured height exhaustion must never strand remaining text.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifacts"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer;
    for(int count:{50,600}) {
        Document d; ObjectId id=0; StoryId merged=0; ParagraphId tall=0,spanning=0;
        d.edit("Tall row inside span",[&](Edit& e) {
            e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,1,5,3); e.set_table_header_rows(id,1); e.set_table_row_height(id,0,{RowHeightRule::exact,600});
            e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),0,0)).blocks.front().id,0},"TallHeader");
            merged=e.merge_table_cells(id,{1,0,3,1}); spanning=find_story(e.state(),merged).blocks.front().id; e.insert({spanning,0},text("Shared",20));
            for(std::size_t row=1;row<=3;++row) e.set_table_row_height(id,row,{RowHeightRule::automatic,0,true});
            tall=find_story(e.state(),table_cell_at(find_table(e.state(),id),2,1)).blocks.front().id; e.insert({tall,0},text("Tall",count));
            auto style=find_paragraph(e.state(),tall).style; style.layout.widow_control=true; e.set_style(tall,style);
            e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),1,2)).blocks.front().id,0},"BeforeTall");
            e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),3,2)).blocks.front().id,0},"AfterTall");
            e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),4,2)).blocks.front().id,0},"FinalTail");
        });
        const auto source=d.snapshot(); const auto out=layout_document(source,fonts); require(out.pages.size()>3 && out.issues.empty() && d.snapshot()==source,"Tall connected row did not continue immutably");
        std::map<ParagraphId,std::size_t> coverage; std::size_t tall_parts=0; bool closed=false,continued=false;
        for(std::size_t page=0;page<out.pages.size();++page) {
            std::set<StoryId> owners;
            for(const auto& row:out.pages[page].rows) {
                require(row.top>=300 && row.top+row.height<=3900+.001,"Logical row part escaped body");
                if(row.table==id && row.row==2) { ++tall_parts; continued|=row.continues_before; closed|=!row.continues_after; require(row.source_height>3000,"Tall row lost its source measurement"); }
            }
            for(const auto& cell:out.pages[page].cells) {
                require(owners.insert(cell.story).second,"One cell owner emitted twice on one page");
                if(cell.story==merged) { const auto hit=hit_test(out,page,cell.left+1,cell.top+cell.height/2); require(paragraph_story(*source,hit.at.paragraph)==merged,"Spanning blank frame hit another owner"); }
            }
            for(const auto& line:out.pages[page].lines) if(!line.repeated && !line.runs.empty()) {
                const auto before=coverage[line.paragraph]; const auto& original=find_paragraph(*source,line.paragraph).text;
                require(line.first>=before && original.substr(before,line.first-before).find_first_not_of('\n')==std::string::npos,"Tall span source bytes skipped/repeated"); coverage[line.paragraph]=line.last;
                const auto point=line_point(line,line.carets[0].x+1,line.top+line.height/2); require(hit_test(out,page,point.x,point.y).at.paragraph==line.paragraph,"Tall part hit another paragraph");
            }
        }
        require(tall_parts>3 && continued && closed,"Tall row continuation flags did not close");
        for(const auto& p:source->paragraphs) if(!p->text.empty()) require(coverage[p->id]==p->text.size(),"Canonical tall span text omitted");
        require(table_row_heights(out,id)[2]>3000,"Logical height query used the last physical part");
        const auto selection=selection_boxes(out,{{{tall,0}},{{tall,find_paragraph(*source,tall).text.size()}}}); std::set<std::size_t> selected;
        for(const auto& box:selection) selected.insert(box.page); require(selected.size()>3,"Tall-row selection lost continuation pages");
        if(count==50) {
            renderer.write_pdf(out,directory/"tall-span.pdf");
            d.edit("Align tall span",[&](Edit& e) { e.set_cell_vertical_alignment(merged,CellVerticalAlignment::bottom); }); (void)layout_document(d.snapshot(),fonts); d.undo();
            d.edit("Nested contents",[&](Edit& e) { const auto child=e.insert_table(merged,1,10,1); e.set_table_header_rows(child,1); for(std::size_t row=0;row<10;++row) { e.set_table_row_height(child,row,{RowHeightRule::exact,500}); e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),child),row,0)).blocks.front().id,0},"NestedTall"+std::to_string(row)); } });
            renderer.write_pdf(layout_document(d.snapshot(),fonts),directory/"tall-span-nested.pdf"); d.undo();
            require(layout_document(d.snapshot(),fonts).pages[1].cells==out.pages[1].cells,"Tall span Undo lost geometry");
        }
    }
    // Minimum is total physical height, including across page pieces; exact stays
    // intact. This also covers a blank/minimum-only tail after all ink is consumed.
    Document minimum; ObjectId table=0;
    minimum.edit("Tall minimum",[&](Edit& e) { e.set_page({7200,4200,300,300,300,300}); table=e.insert_table(body_story,0,1,1); e.set_table_row_height(table,0,{RowHeightRule::minimum,10000,true}); });
    const auto min_pages=layout_document(minimum.snapshot(),fonts); double total=0; for(const auto& page:min_pages.pages) for(const auto& row:page.rows) if(row.table==table) total+=row.height;
    require(total>=10000 && min_pages.pages.size()>=3,"Tall minimum height was ignored or rejected");
    std::cout<<"PASS tall logical rows inside spans, 600-line packing debt, source/hit/selection, nested contents, aligned Undo and multi-page minimum\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
