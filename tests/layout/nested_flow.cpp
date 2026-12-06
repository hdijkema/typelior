// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace turjan;
namespace { void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); } }
// Complete nested bands travel with their own cells/lines, never as clipped
// pictures. Parent and child headers share source IDs across physical pages.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    Document d; ObjectId outer=0,inner=0; ParagraphId before=0,after=0; std::vector<StoryId> parent,child;
    d.edit("Nested continuation fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); outer=e.insert_table(body_story,1,3,2); parent=find_table(e.state(),outer).cells;
        e.set_table_header_rows(outer,1); e.set_table_row_height(outer,0,{RowHeightRule::exact,600}); e.set_table_row_height(outer,1,{RowHeightRule::automatic,0,true});
        e.insert({find_story(e.state(),parent[0]).blocks.front().id,0},"OuterHeader");
        before=find_story(e.state(),parent[2]).blocks.front().id; e.insert({before,0},"Before caf\xc3\xa9");
        auto style=find_paragraph(e.state(),before).style; style.layout.keep_with_next=true; e.set_style(before,style);
        inner=e.insert_table(parent[2],1,18,2); child=find_table(e.state(),inner).cells; e.set_table_header_rows(inner,2);
        auto props=find_table(e.state(),inner).properties; props.style=TableStyle::blue; props.header_row=true; props.banded_rows=true; e.set_table_properties(inner,props);
        for(std::size_t row=0;row<18;++row) {
            e.set_table_row_height(inner,row,{RowHeightRule::exact,500});
            for(std::size_t col=0;col<2;++col) e.insert({find_story(e.state(),child[row*2+col]).blocks.front().id,0},(row<2 ? "InnerH" : "Data")+std::to_string(row)+"C"+std::to_string(col));
        }
        after=e.append_paragraph(parent[2],"AfterNested");
        e.insert({find_story(e.state(),parent[3]).blocks.front().id,0},"Side");
        e.insert({find_story(e.state(),parent[4]).blocks.front().id,0},"Tail");
    });
    const auto source=d.snapshot(); const auto out=layout_document(source,fonts);
    require(out.pages.size()>=4 && out.issues.empty() && d.snapshot()==source,"Nested row continuation failed or changed source");
    std::set<std::size_t> logical_rows; std::set<std::pair<ParagraphId,std::size_t>> ink;
    std::size_t nested_pages=0,source_cells=0,copied_headers=0,parent_blank_hits=0,side_blank_hits=0;
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto& geometry=out.pages[page]; bool has_child=false; std::size_t headers=0;
        for(const auto& row:geometry.rows) {
            require(row.top>=300 && row.top+row.height<=3900+.001,"Nested band escaped page body");
            if(row.table==inner) { has_child=true; require(row.height==500 && !row.continues_before && !row.continues_after,"A nested source row was stretched or split"); if(!row.repeated) require(logical_rows.insert(row.row).second,"Nested logical row emitted twice"); }
        }
        for(const auto& cell:geometry.cells) {
            if(cell.table==inner) {
                const auto bounds=visible_vertical_bounds(cell); require(bounds.bottom-bounds.top==500,"Intact nested row was ancestor-clipped");
                if(cell.row<2) { ++headers; require(cell.repeated==(page>0),"Nested header lost repeated-source occurrence flag"); if(cell.repeated) ++copied_headers; }
                else require(!cell.repeated,"Nested data became a repeated header");
                if(!cell.repeated) ++source_cells;
            }
            if(page && cell.story==parent[2]) {
                const auto hit=hit_test(out,page,cell.left+1,cell.top+cell.height/2);
                require(paragraph_story(*source,hit.at.paragraph)==parent[2],"Parent blank margin hit another story"); ++parent_blank_hits;
            }
            if(page && cell.story==parent[3]) {
                const auto hit=hit_test(out,page,cell.left+cell.width/2,cell.top+cell.height/2);
                require(paragraph_story(*source,hit.at.paragraph)==parent[3],"Short sibling continuation lost its parent story"); ++side_blank_hits;
            }
        }
        if(has_child) { ++nested_pages; require(headers==4,"Nested header prefix missing or duplicated on a page"); }
        for(const auto& line:geometry.lines) if(!line.runs.empty() && !line.repeated) require(ink.insert({line.paragraph,line.first}).second,"Nested continuation duplicated source ink");
        for(const auto& line:geometry.lines) if(line.story==child[8]) {
            const auto point=line_point(line,line.carets[0].x+1,line.top+line.height/2); const auto hit=hit_test(out,page,point.x,point.y);
            require(hit.page==page && hit.at.paragraph==line.paragraph && paragraph_story(*source,hit.at.paragraph)==child[8],"Nested continuation hit did not choose innermost source");
        }
    }
    require(logical_rows.size()==18 && source_cells==36 && copied_headers==4*(nested_pages-1),"Nested source ownership/header conservation failed");
    require(parent_blank_hits && side_blank_hits,"Nested fixture did not cover parent/sibling blank hits");
    for(auto owner:child) require(ink.contains({find_story(*source,owner).blocks.front().id,0}),"Nested source text omitted");
    require(ink.contains({before,0}) && ink.contains({after,0}),"Parent text around nested table was omitted");
    const auto heights=table_row_heights(out,inner); require(heights.size()==18 && std::all_of(heights.begin(),heights.end(),[](double h) { return h==500; }),"Nested physical continuation changed logical source heights");
    const auto header=find_story(*source,child[0]).blocks.front().id;
    const auto selected=selection_boxes(out,{{{header,0}},{{header,find_paragraph(*source,header).text.size()}}}); require(selected.size()==nested_pages,"Nested header selection missed copied occurrences");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer; renderer.write_pdf(out,directory/"nested-rows.pdf");
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto rgb=renderer.rasterize(out,page,0,0,480,280,96./1440); std::ofstream ppm(directory/("page-"+std::to_string(page)+".ppm"),std::ios::binary);
        ppm<<"P6\n480 280\n255\n"; ppm.write(reinterpret_cast<const char*>(rgb.rgb.data()),static_cast<std::streamsize>(rgb.rgb.size()));
    }
    // Independent sibling child tables consume different prefixes. Once the
    // shorter child ends it must not repeat its headers on later parent pieces.
    ObjectId peer=0;
    d.edit("Independent sibling child",[&](Edit& e) {
        peer=e.insert_table(parent[3],1,8,1); e.set_table_header_rows(peer,1);
        for(std::size_t row=0;row<8;++row) {
            e.set_table_row_height(peer,row,{RowHeightRule::exact,500});
            e.insert({find_story(e.state(),find_table(e.state(),peer).cells[row]).blocks.front().id,0},"Peer"+std::to_string(row));
        }
    });
    const auto peers=layout_document(d.snapshot(),fonts); std::set<std::size_t> peer_rows; std::size_t peer_pages=0;
    for(const auto& page:peers.pages) {
        bool present=false; std::size_t headers=0;
        for(const auto& row:page.rows) if(row.table==peer) {
            present=true; if(row.row==0) ++headers;
            if(!row.repeated) require(peer_rows.insert(row.row).second,"Sibling child source row duplicated");
        }
        if(present) { ++peer_pages; require(headers==1,"Independent sibling child header prefix missing/duplicated"); }
    }
    require(peer_rows.size()==8 && peer_pages>1 && peer_pages<nested_pages,"Independent sibling child did not exhaust before its peer"); d.undo();
    // Atomic child spans/rotated paragraphs preserve full local geometry while
    // parent fragments move it. Recursive child-band splitting is still guarded.
    d.edit("Atomic complex child band",[&](Edit& e) {
        e.merge_table_cells(inner,{5,0,2,1}); e.set_cell_vertical_alignment(child[10],CellVerticalAlignment::center); e.set_cell_text_direction(child[10],CellTextDirection::clockwise);
    });
    const auto complex=layout_document(d.snapshot(),fonts); bool rotated=false;
    for(std::size_t page=0;page<complex.pages.size();++page) for(const auto& line:complex.pages[page].lines) if(line.story==child[10]) {
        rotated=true; require(line.rotation.direction==CellTextDirection::clockwise,"Nested atomic band lost rotation");
        const auto point=line_point(line,line.carets[0].x+1,line.top+line.height/2); const auto hit=hit_test(complex,page,point.x,point.y);
        require(hit.at.paragraph==line.paragraph,"Moved nested rotation lost inverse hit frame");
    }
    require(rotated,"Complex nested band source disappeared"); renderer.write_pdf(complex,directory/"nested-complex.pdf"); d.undo();
    d.edit("No nested repeat prefix",[&](Edit& e) { e.set_table_header_rows(inner,0); }); const auto plain=layout_document(d.snapshot(),fonts);
    for(const auto& page:plain.pages) for(const auto& row:page.rows) if(row.table==inner) require(!row.repeated,"Disabled nested headers still repeat"); d.undo();
    // A fitting kept child table moves whole to a fresh parent piece, even if a
    // long sibling means that the outer row itself spans several pages.
    d.edit("Keep a fitting child",[&](Edit& e) {
        while(find_table(e.state(),inner).rows>3) e.remove_table_row(inner,find_table(e.state(),inner).rows-1);
        auto p=find_table(e.state(),inner).properties; p.keep_together=true; e.set_table_properties(inner,p);
        auto style=find_paragraph(e.state(),before).style; style.layout.keep_with_next=false; style.layout.space_after=1000; e.set_style(before,style);
    });
    const auto kept=layout_document(d.snapshot(),fonts); std::set<std::size_t> child_pages;
    for(std::size_t page=0;page<kept.pages.size();++page) for(const auto& row:kept.pages[page].rows) if(row.table==inner) child_pages.insert(page);
    require(child_pages.size()==1 && *child_pages.begin()>0,"Fitting kept child table was split on a partial parent page"); d.undo();
    for(int failure=0;failure<3;++failure) {
        d.edit("Unsupported nested split profile",[&](Edit& e) {
            if(failure==0) e.set_table_row_height(inner,5,{RowHeightRule::exact,4000,true});
            if(failure==1) e.set_table_header_rows(inner,18);
            if(failure==2) e.merge_table_cells(outer,{1,0,2,1});
        });
        const auto state=d.snapshot(); bool failed=false; try { (void)layout_document(state,fonts); } catch(const std::invalid_argument&) { failed=true; }
        require(failed && d.snapshot()==state,"Oversized nested band/header or outer span was silently clipped"); d.undo();
    }
    const auto restored=layout_document(d.snapshot(),fonts); require(restored.pages[1].cells==out.pages[1].cells,"Nested history lost exact continuation geometry");
    std::cout<<"PASS nested band pagination, two header levels, logical heights, source/hit/selection, complex child bands and guarded profiles\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
