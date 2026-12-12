// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
struct ParagraphInput { std::string text; bool next=false,lines=false,widow=false; Twips before=0,after=0; };
// Exact synthetic metrics distinguish each feasible boundary without relying on
// a Word installation, local system fonts, user files or native clipboard state.
std::unique_ptr<Document> fixture(const std::vector<ParagraphInput>& inputs,std::vector<ParagraphId>& ids,Twips before=0) {
    auto d=std::make_unique<Document>();
    d->edit("Cell keep fixture",[&](Edit& e) {
        e.set_page({7200,2400,200,200,200,200});
        auto base=find_paragraph(e.state(),1).style; base.character.size=160; base.layout.line_spacing={LineSpacingRule::exact,200}; base.layout.space_after=before; e.set_style(1,base);
        base.layout.space_after=0;
        const auto id=e.insert_table(body_story,1,2,2); const auto cells=find_table(e.state(),id).cells;
        e.set_table_header_rows(id,1); e.set_table_row_height(id,0,{RowHeightRule::exact,400}); e.set_table_row_height(id,1,{RowHeightRule::automatic,0,true});
        for(auto cell:cells) { e.set_cell_margins(cell,{0,0,0,0}); e.set_style(find_story(e.state(),cell).blocks.front().id,base); }
        e.insert({find_story(e.state(),cells[0]).blocks.front().id,0},"Header");
        for(std::size_t n=0;n<inputs.size();++n) {
            const auto p=n ? e.append_paragraph(cells[2],inputs[n].text) : find_story(e.state(),cells[2]).blocks.front().id;
            if(!n) e.insert({p,0},inputs[n].text);
            auto style=base; style.layout.keep_with_next=inputs[n].next; style.layout.keep_lines=inputs[n].lines; style.layout.widow_control=inputs[n].widow; style.layout.space_before=inputs[n].before; style.layout.space_after=inputs[n].after; e.set_style(p,style); ids.push_back(p);
        }
    });
    return d;
}
std::string numbered(const std::string& prefix,int count) {
    std::string s; for(int n=0;n<count;++n) { if(n) s+='\n'; s+=prefix+std::to_string(n); } return s;
}
// Find the physical occurrence of one canonical paragraph/line start.
std::size_t page_at(const LayoutResult& layout,ParagraphId paragraph,std::size_t byte=0) {
    for(std::size_t page=0;page<layout.pages.size();++page) for(const auto& line:layout.pages[page].lines)
        if(line.paragraph==paragraph && line.first==byte) return page;
    throw std::runtime_error("Missing canonical cell line");
}
// Every real source line is emitted once; no header-only continuation or ink
// outside the data body is accepted. Empty caret-only pieces are not text.
void validate(const LayoutResult& out,const std::vector<ParagraphId>& ids) {
    std::set<std::pair<ParagraphId,std::size_t>> seen;
    for(const auto& page:out.pages) {
        for(const auto& row:page.rows) require(row.top>=200 && row.top+row.height<=2200+.001,"Cell keep fragment escaped page body");
        if(!page.rows.empty()) require(std::any_of(page.rows.begin(),page.rows.end(),[](const auto& row) { return row.row==1; }),"Cell keep emitted an orphan header");
        for(const auto& line:page.lines) if(std::find(ids.begin(),ids.end(),line.paragraph)!=ids.end() && !line.runs.empty()) {
            require(seen.insert({line.paragraph,line.first}).second,"Cell keep duplicated source ink");
            const auto visible=visible_vertical_bounds(line); require(visible.bottom-visible.top+.001>=line.height,"Cell keep sliced a line");
        }
    }
    for(auto id:ids) {
        const auto& text=find_paragraph(*out.document,id).text;
        const auto lines=1+static_cast<std::size_t>(std::count(text.begin(),text.end(),'\n'));
        const auto actual=std::count_if(seen.begin(),seen.end(),[&](const auto& key) { return key.first==id; });
        require(static_cast<std::size_t>(actual)==lines,"Cell keep lost canonical source lines");
    }
}
}
// Qualify feasible and impossible paragraph links using canonical source IDs,
// exact page geometry and independently searchable PDF output.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer;
    std::vector<ParagraphId> ids;
    auto d=fixture({{numbered("Lead",5)},{"HeadingA",true},{numbered("FollowA",3),false,false,true},{numbered("Tail",10)}},ids);
    const auto source=d->snapshot(); const auto linked=layout_document(source,fonts); validate(linked,ids);
    require(page_at(linked,ids[1])==1 && page_at(linked,ids[2])==1 && d->snapshot()==source,"Feasible heading/following start detached or changed source");
    renderer.write_pdf(linked,directory/"linked.pdf");
    d->edit("Unlink heading",[&](Edit& e) { auto style=find_paragraph(e.state(),ids[1]).style; style.layout.keep_with_next=false; e.set_style(ids[1],style); });
    const auto unlinked=layout_document(d->snapshot(),fonts); validate(unlinked,ids);
    require(page_at(unlinked,ids[1])==0 && page_at(unlinked,ids[2])==1,"Fixture did not distinguish cell keep-next from ordinary flow");
    renderer.write_pdf(unlinked,directory/"unlinked.pdf");
    d->undo(); const auto undone=layout_document(d->snapshot(),fonts); require(undone.pages[0].cells==linked.pages[0].cells && page_at(undone,ids[1])==1,"Cell keep Undo lost pagination");
    ids.clear(); auto orphan=fixture({{"HeadingB",true},{numbered("FollowB",3),false,false,true},{numbered("TailB",10)}},ids,1000);
    const auto reserved=layout_document(orphan->snapshot(),fonts); validate(reserved,ids);
    require(reserved.pages[0].cells.empty() && page_at(reserved,ids[0])==1 && page_at(reserved,ids[1])==1,"Header reservation ignored the linked first cell fragment"); renderer.write_pdf(reserved,directory/"header-reservation.pdf");
    ids.clear(); auto chain=fixture({{numbered("LeadC",5)},{"ChainA",true},{"ChainB",true},{numbered("ChainC",2),false,true,true},{numbered("TailC",10)}},ids);
    const auto grouped=layout_document(chain->snapshot(),fonts); validate(grouped,ids);
    require(page_at(grouped,ids[1])==1 && page_at(grouped,ids[2])==1 && page_at(grouped,ids[3])==1,"Feasible multi-paragraph keep chain was split"); renderer.write_pdf(grouped,directory/"chain.pdf");
    ids.clear(); auto tail=fixture({{numbered("Long",14),true,false,true},{numbered("Following",2),false,true,true}},ids);
    const auto tailed=layout_document(tail->snapshot(),fonts); validate(tailed,ids);
    const auto text=find_paragraph(*tail->snapshot(),ids[0]).text;
    require(page_at(tailed,ids[0],text.find("Long12"))==page_at(tailed,ids[1]) && page_at(tailed,ids[0],text.find("Long13"))==page_at(tailed,ids[1]),"Long linked paragraph lost its feasible two-line tail with the successor"); renderer.write_pdf(tailed,directory/"tail.pdf");
    ids.clear(); auto spaced=fixture({{numbered("LeadS",5),false,false,false,0,150},{"HeadingS",true,false,false,100,100},{numbered("FollowS",3),false,false,true,100,0},{numbered("TailS",10)}},ids);
    const auto gaps=layout_document(spaced->snapshot(),fonts); validate(gaps,ids);
    const auto heading_page=page_at(gaps,ids[1]); require(heading_page==page_at(gaps,ids[2]),"Paragraph gaps broke a feasible cell link");
    const LineBox* heading_line=nullptr; const LineBox* following_line=nullptr;
    for(const auto& line:gaps.pages[heading_page].lines) { if(line.paragraph==ids[1] && !line.first) heading_line=&line; if(line.paragraph==ids[2] && !line.first) following_line=&line; }
    require(heading_line && following_line && std::abs(following_line->top-heading_line->top-300)<.001,"Cell link did not preserve the maximum of adjacent paragraph distances");
    renderer.write_pdf(gaps,directory/"spacing.pdf");
    ids.clear(); auto conflict=fixture({{numbered("Kept",7),true,true,true},{numbered("Next",2),false,true,true}},ids);
    const auto relaxed=layout_document(conflict->snapshot(),fonts); validate(relaxed,ids);
    require(page_at(relaxed,ids[0])==0 && page_at(relaxed,ids[1])==1,"Impossible link overrode feasible keep-lines constraints");
    for(const auto& page:relaxed.pages) { std::size_t lines=0; for(const auto& line:page.lines) if(line.paragraph==ids[0] && !line.runs.empty()) ++lines; require(!lines || lines==7,"Relaxed link split an otherwise fitting kept paragraph"); }
    renderer.write_pdf(relaxed,directory/"conflict.pdf");
    ids.clear(); std::vector<ParagraphInput> many;
    for(int n=0;n<600;++n) many.push_back({"Linked"+std::to_string(n),true,true,true});
    auto huge=fixture(many,ids); const auto start=std::chrono::steady_clock::now(); const auto progressed=layout_document(huge->snapshot(),fonts); validate(progressed,ids);
    require(progressed.pages.size()>50 && progressed.pages.size()<100,"Oversized keep chain did not make bounded progress");
    std::cout<<"600 linked paragraphs: "<<progressed.pages.size()<<" pages, "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
    std::cout<<"PASS cell keep chains, widow tails, header reservation, preference relaxation, Undo and source conservation\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
