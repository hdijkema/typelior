// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
std::string lines(const char* prefix,int count) {
    std::string text;
    for(int n=0;n<count;++n) { if(n) text+="\n"; text+=prefix+std::to_string(n)+" caf\xc3\xa9"; }
    return text;
}
}
// Connected row spans retain one source owner; whole logical rows schedule
// independent text prefixes without duplicating text or changing source heights.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifacts"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    Document d; ObjectId id=0; StoryId merged=0,staggered=0; ParagraphId paragraph=0;
    d.edit("Connected span fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,1,10,3); e.set_table_header_rows(id,1);
        e.set_table_row_height(id,0,{RowHeightRule::exact,600});
        e.insert({find_story(e.state(),find_table(e.state(),id).cells[0]).blocks.front().id,0},"SpanHeader");
        merged=e.merge_table_cells(id,{1,0,8,1}); staggered=e.merge_table_cells(id,{3,1,4,1});
        paragraph=find_story(e.state(),merged).blocks.front().id; e.insert({paragraph,0},lines("Span",17));
        auto style=find_paragraph(e.state(),paragraph).style; style.layout.widow_control=true; style.layout.keep_with_next=true; e.set_style(paragraph,style);
        e.insert({find_story(e.state(),staggered).blocks.front().id,0},lines("Peer",8));
        for(std::size_t row=1;row<=8;++row) {
            e.set_table_row_height(id,row,{RowHeightRule::minimum,720});
            e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),row,2)).blocks.front().id,0},"Row"+std::to_string(row));
        }
        e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),9,2)).blocks.front().id,0},"SpanTail");
    });
    bool failed=false; try { (void)layout_document(d.snapshot(),fonts); } catch(const std::invalid_argument&) { failed=true; }
    require(failed,"An unsplittable connected span was clipped");
    d.edit("Allow every connected row",[&](Edit& e) { for(std::size_t row=1;row<=8;++row) e.set_table_row_height(id,row,{RowHeightRule::minimum,720,true}); });
    std::cerr<<"span stage: base layout\n"; const auto source=d.snapshot(); const auto out=layout_document(source,fonts);
    require(out.pages.size()>=3 && out.issues.empty() && d.snapshot()==source,"Connected span did not continue immutably");
    Document reference(d.checkpoint()); reference.edit("Tall measurement only",[&](Edit& e) { e.set_page({7200,24000,300,300,300,300}); });
    const auto measured=layout_document(reference.snapshot(),fonts); const auto logical=table_row_heights(measured,id);
    require(table_row_heights(out,id)==logical,"Span page tails overwrote logical row measurements");
    std::set<std::size_t> rows; std::map<ParagraphId,std::size_t> coverage; std::size_t occurrences=0; bool grown=false;
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto& geometry=out.pages[page]; std::set<std::tuple<double,double,double,double>> borders;
        for(const auto& edge:geometry.borders) require(borders.emplace(edge.x1,edge.y1,edge.x2,edge.y2).second,"Span junction duplicated a shared border");
        std::size_t first=10,last=0;
        for(const auto& row:geometry.rows) if(row.table==id && !row.repeated) {
            require(rows.insert(row.row).second && !row.continues_before && !row.continues_after,"A whole source row was duplicated/split");
            require(row.top>=300 && row.top+row.height<=3900+.001,"Span source row escaped body");
            if(row.row>=1 && row.row<=8) { first=std::min(first,row.row); last=std::max(last,row.row+1); grown|=row.height>row.source_height+.001; }
        }
        for(const auto& cell:geometry.cells) if(cell.story==merged) {
            ++occurrences; require(cell.row==1 && cell.rows==8 && cell.continues_before==(first>1) && cell.continues_after==(last<9),"Merged owner lost source extent/continuation flags");
            require(cell.top>=300 && cell.top+cell.height<=3900+.001,"Merged frame escaped body");
            const auto hit=hit_test(out,page,cell.left+1,cell.top+cell.height/2);
            require(paragraph_story(*source,hit.at.paragraph)==merged,"Blank merged frame hit another owner");
        }
        for(const auto& line:geometry.lines) if(!line.repeated && !line.runs.empty()) {
            const auto covered=coverage[line.paragraph]; const auto& text=find_paragraph(*source,line.paragraph).text;
            require(line.first>=covered && text.substr(covered,line.first-covered).find_first_not_of('\n')==std::string::npos,"Source span bytes duplicated/skipped"); coverage[line.paragraph]=line.last;
            const auto p=line_point(line,line.carets[0].x+1,line.top+line.height/2); const auto hit=hit_test(out,page,p.x,p.y);
            require(hit.at.paragraph==line.paragraph,"Span line hit another source paragraph");
        }
    }
    require(rows.size()==10 && occurrences>=3 && grown,"Span source rows or terminal-tail growth not covered");
    for(const auto& p:source->paragraphs) if(!p->text.empty()) require(coverage[p->id]==p->text.size(),"Canonical span text omitted");
    const auto selected=selection_boxes(out,{{{paragraph,0}},{{paragraph,find_paragraph(*source,paragraph).text.size()}}});
    std::set<std::size_t> selected_pages; for(const auto& box:selected) selected_pages.insert(box.page); require(selected_pages.size()>1,"Merged source selection did not cross pages");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer; renderer.write_pdf(out,directory/"span-flow.pdf");
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto rgb=renderer.rasterize(out,page,0,0,480,280,96./1440); std::ofstream ppm(directory/("page-"+std::to_string(page)+".ppm"),std::ios::binary);
        ppm<<"P6\n480 280\n255\n"; ppm.write(reinterpret_cast<const char*>(rgb.rgb.data()),static_cast<std::streamsize>(rgb.rgb.size()));
    }
    d.edit("Span without headers",[&](Edit& e) { e.set_table_header_rows(id,0); });
    std::cerr<<"span stage: no headers\n"; const auto plain=layout_document(d.snapshot(),fonts);
    for(const auto& page:plain.pages) {
        const auto top=page.rows.front().top; double width=0;
        for(const auto& edge:page.borders) if(edge.y1==top && edge.y2==top) width+=std::abs(edge.x2-edge.x1);
        require(std::abs(width-6600)<.001,"Continued merged frame lacks a closed top border");
    }
    d.undo();
    d.edit("Nested contents in a spanning owner",[&](Edit& e) {
        const auto child=e.insert_table(merged,1,6,1); e.set_table_header_rows(child,1);
        for(std::size_t row=0;row<6;++row) { e.set_table_row_height(child,row,{RowHeightRule::exact,500}); e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),child),row,0)).blocks.front().id,0},"NestedSpan"+std::to_string(row)); }
    });
    std::cerr<<"span stage: nested\n"; renderer.write_pdf(layout_document(d.snapshot(),fonts),directory/"span-nested.pdf"); d.undo();
    for(int mode=0;mode<4;++mode) {
        d.edit("Guarded connected span",[&](Edit& e) {
            if(mode==0) e.set_table_row_height(id,3,{RowHeightRule::minimum,720,false});
            if(mode==1) e.set_table_row_height(id,3,{RowHeightRule::exact,720,true});
            if(mode==2) e.set_cell_vertical_alignment(merged,CellVerticalAlignment::center);
            if(mode==3) e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),2,2)).blocks.front().id,0},lines("TooTall",30));
        });
        const auto state=d.snapshot(); failed=false; try { (void)layout_document(state,fonts); } catch(const std::invalid_argument&) { failed=true; }
        require(failed && d.snapshot()==state,"Unsupported connected span silently clipped or mutated source"); d.undo();
    }
    require(layout_document(d.snapshot(),fonts).pages[1].cells==out.pages[1].cells,"Span Undo lost exact page geometry");
    // A fitting kept paragraph in a one-column span needs a real starting
    // prefix, not merely a first-row frame. Reserve it before placing headers.
    Document kept; ParagraphId kept_text=0;
    kept.edit("Kept spanning start",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); e.insert({1,0},"Introduction");
        auto intro=find_paragraph(e.state(),1).style; intro.layout.space_after=720; e.set_style(1,intro);
        const auto table=e.insert_table(body_story,1,6,1); e.set_table_header_rows(table,1); e.set_table_row_height(table,0,{RowHeightRule::exact,600});
        e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),table),0,0)).blocks.front().id,0},"KeptSpanHeader");
        const auto owner=e.merge_table_cells(table,{1,0,5,1}); kept_text=find_story(e.state(),owner).blocks.front().id;
        e.insert({kept_text,0},lines("Kept",10)); auto style=find_paragraph(e.state(),kept_text).style; style.layout.keep_lines=true; e.set_style(kept_text,style);
        for(std::size_t row=1;row<6;++row) e.set_table_row_height(table,row,{RowHeightRule::minimum,720,true});
    });
    const auto kept_pages=layout_document(kept.snapshot(),fonts); std::set<std::size_t> kept_ink;
    for(std::size_t page=0;page<kept_pages.pages.size();++page) for(const auto& line:kept_pages.pages[page].lines) if(line.paragraph==kept_text && !line.runs.empty()) kept_ink.insert(page);
    require(kept_ink.size()==1 && *kept_ink.begin()>0 && kept_pages.pages[0].cells.empty(),"Kept spanning start split or orphaned its header on a partial page");
    std::cout<<"PASS connected vertical spans, whole logical rows, staggered owners, terminal tails, source/hit/selection, nested flow and explicit guards\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
