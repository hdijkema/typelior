// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
std::string text(int count) {
    std::string result;
    for(int n=0;n<count;++n) { if(n) result+="\n"; result+="Line"+std::to_string(n)+" UTF-8 café"; }
    return result;
}
}
// Different cells consume different line prefixes. Geometry is derived; source
// stories, byte offsets and immutable history are the only editing authority.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    require(text(1).find("\xc3\xa9")!=std::string::npos,"Fixture lost the UTF-8 accented character");
    Document d; ObjectId id=0; ParagraphId paragraph=0; std::vector<StoryId> owners;
    d.edit("Continuation fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,1,3,2); owners=find_table(e.state(),id).cells;
        e.set_table_header_rows(id,1); e.set_table_row_height(id,0,{RowHeightRule::exact,600});
        paragraph=find_story(e.state(),owners[2]).blocks.front().id; e.insert({paragraph,0},text(31));
        auto style=find_paragraph(e.state(),paragraph).style; style.character.size=280; style.layout.widow_control=true; e.set_style(paragraph,style);
        e.insert({find_story(e.state(),owners[0]).blocks.front().id,0},"Header");
        const auto other=find_story(e.state(),owners[3]).blocks.front().id; e.insert({other,0},"Short cell");
        style=find_paragraph(e.state(),other).style; style.character.size=420; e.set_style(other,style);
        e.insert({find_story(e.state(),owners[4]).blocks.front().id,0},"Tail");
    });
    bool rejected=false; try { (void)layout_document(d.snapshot(),fonts); } catch(const std::invalid_argument&) { rejected=true; }
    require(rejected,"An unsplittable oversized source row was truncated");
    d.edit("Allow continuation",[&](Edit& e) { e.set_table_row_height(id,1,{RowHeightRule::minimum,720,true}); });
    const auto state=d.snapshot(); const auto out=layout_document(state,fonts);
    require(out.pages.size()>=3 && out.issues.empty() && d.snapshot()==state,"Simple oversized row did not paginate without source changes");
    std::set<std::size_t> starts; std::size_t line_count=0,pieces=0,empty_hits=0;
    double logical_height=0;
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto& geometry=out.pages[page]; require(!geometry.cells.empty(),"Row continuation produced a blank page");
        require(std::any_of(geometry.rows.begin(),geometry.rows.end(),[](const auto& row) { return row.row==0; }),"Continuation lost repeated header");
        for(const auto& row:geometry.rows) if(row.table==id && row.row==1) {
            require(row.continues_before==(pieces>0),"Continuation row start flag incorrect"); ++pieces;
            require(row.source_height>3000 && row.top+row.height<=3900+.001,"Fragment escaped page body or lost measured source height");
            if(!logical_height) logical_height=row.source_height;
            require(row.source_height==logical_height,"Continuation pieces disagree on logical row height");
        }
        for(const auto& line:geometry.lines) if(line.paragraph==paragraph && !line.runs.empty()) {
            require(starts.insert(line.first).second,"Source line was painted twice"); ++line_count;
            const auto v=visible_vertical_bounds(line); require(v.bottom-v.top+.001>=line.height,"A line was sliced by row continuation");
            const auto hit=hit_test(out,page,line.carets[0].x,line.top+line.height/2);
            require(hit.page==page && hit.at.paragraph==paragraph && hit.at.byte_offset==line.first,"Fragment line did not hit canonical UTF-8 offset");
        }
        if(page) for(const auto& cell:geometry.cells) if(cell.story==owners[3]) {
            const auto hit=hit_test(out,page,cell.left+cell.width/2,cell.top+cell.height/2);
            require(paragraph_story(*state,hit.at.paragraph)==owners[3],"Blank continuation selected another cell's source"); ++empty_hits;
        }
    }
    require(line_count==31 && pieces>=3 && empty_hits>=2,"Row flow lost lines or blank-cell continuation coverage");
    require(table_row_heights(out,id)[1]==logical_height,"Physical fragments replaced logical row sizing");
    const auto selection=selection_boxes(out,{{{paragraph,0}},{{paragraph,find_paragraph(*state,paragraph).text.size()}}});
    std::set<std::size_t> selected_pages; for(const auto& box:selection) selected_pages.insert(box.page);
    require(selected_pages.size()==pieces,"Selection did not span source row continuations");
    const auto dir=std::filesystem::path(argv[2]); std::filesystem::create_directories(dir); PageRenderer renderer;
    renderer.write_pdf(out,dir/"row-fragments.pdf");
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto rgb=renderer.rasterize(out,page,0,0,480,280,96./1440); std::ofstream ppm(dir/("page-"+std::to_string(page)+".ppm"),std::ios::binary);
        ppm<<"P6\n480 280\n255\n"; ppm.write(reinterpret_cast<const char*>(rgb.rgb.data()),static_cast<std::streamsize>(rgb.rgb.size()));
    }
    // Horizontal merges share one owner and are safe in the first profile.
    d.edit("Horizontal merge",[&](Edit& e) { e.merge_table_cells(id,{1,0,1,2}); });
    require(layout_document(d.snapshot(),fonts).pages.size()>=3,"Horizontal merge prevented simple continuation"); d.undo();
    // Exact height retains overflow clipping and never becomes continuation.
    d.edit("Exact row",[&](Edit& e) { e.set_table_row_height(id,1,{RowHeightRule::exact,600,true}); });
    const auto exact=layout_document(d.snapshot(),fonts);
    require(exact.pages.size()==1 && !exact.issues.empty() && !exact.pages[0].rows[1].continues_after,"Exact row started splitting or discarded overflow"); d.undo();
    // Unsupported flow remains explicit and never publishes partial layout.
    for(int mode=0;mode<2;++mode) {
        d.edit("Unsupported continuation",[&](Edit& e) {
            if(mode==0) e.set_cell_vertical_alignment(owners[2],CellVerticalAlignment::center);
            if(mode==1) e.merge_table_cells(id,{1,0,2,1});
        });
        const auto before=d.snapshot(); bool failed=false;
        try { (void)layout_document(before,fonts); } catch(const std::invalid_argument&) { failed=true; }
        require(failed && before==d.snapshot(),"Unsupported oversized row was silently split or mutated"); d.undo();
    }
    d.edit("Intact small nested table",[&](Edit& e) { e.insert_table(owners[3],0,1,1); });
    require(layout_document(d.snapshot(),fonts).pages.size()>=3,"A small nested row prevented outer continuation"); d.undo();
    d.edit("Terminal keep-next flag",[&](Edit& e) { auto style=find_paragraph(e.state(),paragraph).style; style.layout.keep_with_next=true; e.set_style(paragraph,style); });
    require(layout_document(d.snapshot(),fonts).pages.size()==out.pages.size(),"Terminal keep-next flag blocked row continuation"); d.undo();
    std::stop_source stop; stop.request_stop(); bool cancelled=false;
    try { (void)layout_document(d.snapshot(),fonts,{},stop.get_token()); } catch(const LayoutCancelled&) { cancelled=true; }
    require(cancelled,"Continuation ignored cancellation");
    // Keep-lines moves a fitting paragraph off a partial page. Long paragraphs
    // relax that preference only when keeping the paragraph is impossible.
    Document keep; ObjectId kept=0;
    keep.edit("Keep-lines cell",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); auto style=find_paragraph(e.state(),1).style; style.layout.space_after=2700; e.set_style(1,style);
        kept=e.insert_table(body_story,1,1,1); e.set_table_row_height(kept,0,{RowHeightRule::automatic,0,true});
        const auto p=find_story(e.state(),find_table(e.state(),kept).cells[0]).blocks.front().id;
        e.insert({p,0},"KeptOne\nKeptTwo"); style=find_paragraph(e.state(),p).style; style.layout.keep_lines=true; e.set_style(p,style);
    });
    const auto held=layout_document(keep.snapshot(),fonts); require(held.pages[0].cells.empty() && held.pages[1].rows.size()==1,"Keep-lines cell broke across pages although it fits fresh");
    d.edit("Long continuation source",[&](Edit& e) { e.insert({paragraph,0},text(1000)+"\n"); });
    const auto start=std::chrono::steady_clock::now(); const auto long_layout=layout_document(d.snapshot(),fonts);
    std::size_t count=0; for(const auto& page:long_layout.pages) for(const auto& line:page.lines) if(line.paragraph==paragraph && !line.runs.empty()) ++count;
    require(count==1031 && long_layout.pages.size()>80,"Long row failed bounded progress or line conservation");
    std::cout<<"Long row: "<<long_layout.pages.size()<<" pages, "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
    Document wrapped; ParagraphId wrapped_text=0;
    wrapped.edit("Soft-wrap continuation",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); const auto table=e.insert_table(body_story,1,1,2);
        e.set_table_row_height(table,0,{RowHeightRule::automatic,0,true});
        wrapped_text=find_story(e.state(),find_table(e.state(),table).cells[0]).blocks.front().id;
        std::string words; for(int n=0;n<100;++n) words+="Words caf\xc3\xa9 with ordinary wrapping. "; e.insert({wrapped_text,0},words);
        auto style=find_paragraph(e.state(),wrapped_text).style; style.layout.keep_lines=true; style.layout.widow_control=true; e.set_style(wrapped_text,style);
    });
    const auto soft=layout_document(wrapped.snapshot(),fonts); require(soft.pages.size()>2,"Soft-wrap fixture did not continue across pages");
    std::size_t next_byte=0;
    for(const auto& page:soft.pages) for(const auto& line:page.lines) if(line.paragraph==wrapped_text) {
        require(line.first==next_byte && line.last>line.first,"Soft-wrapped continuation duplicated or lost canonical source bytes"); next_byte=line.last;
    }
    require(next_byte==find_paragraph(*wrapped.snapshot(),wrapped_text).text.size(),"Soft-wrap continuation lost its trailing source range");
    std::cout<<"PASS per-cell row continuation, headers, UTF-8 hits/selection, PDF, exact/minimum, constraints and guarded profiles\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
