// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <tuple>
using namespace turjan;
namespace { void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); } }
// Repeated instances retain one source and shared canonical paint/input geometry.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifacts"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    Document d; ObjectId id=0; std::vector<StoryId> owners;
    d.edit("Multipage header fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,0,13,2); owners=find_table(e.state(),id).cells;
        auto props=find_table(e.state(),id).properties; props.style=TableStyle::blue; props.header_row=true; e.set_table_properties(id,props); e.set_table_header_rows(id,2);
        for(std::size_t row=0;row<13;++row) {
            e.set_table_row_height(id,row,{RowHeightRule::exact,600});
            for(std::size_t column=0;column<2;++column) { const auto paragraph=find_story(e.state(),owners[row*2+column]).blocks.front().id; e.insert({paragraph,0},row<2 ? std::string(row ? "HeaderB" : "HeaderA")+std::to_string(column) : "Data"+std::to_string(row)+"C"+std::to_string(column)); }
        }
    });
    const auto state=d.snapshot(); const auto out=layout_document(state,fonts); require(out.pages.size()==3,"Unexpected repeated header pagination");
    std::size_t source_cells=0,repeated_cells=0; std::set<std::size_t> body_rows;
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto& geometry=out.pages[page]; require(geometry.rows[0].row==0 && geometry.rows[1].row==1,"Continuation lacks leading multirow header");
        require(geometry.rows[0].repeated==(page>0),"Header occurrence classification incorrect");
        std::set<std::tuple<double,double,double,double>> edges;
        for(const auto& edge:geometry.borders) require(edges.emplace(edge.x1,edge.y1,edge.x2,edge.y2).second,"Continuation junction painted a duplicate border");
        for(const auto& row:geometry.rows) if(row.row>=2) require(body_rows.insert(row.row).second && !row.repeated,"Data row repeated or lost identity");
        for(const auto& cell:geometry.cells) {
            if(cell.repeated) ++repeated_cells; else ++source_cells;
            if(cell.row<2) require(cell.shading.background==0xd9e8fb,"Multirow header style not retained");
        }
        for(std::size_t line=0;line<geometry.lines.size();++line) {
            const auto& box=geometry.lines[line]; if(box.story!=owners[0]) continue;
            const auto point=line_point(box,box.carets[0].x,box.top+box.height/2); const auto hit=hit_test(out,page,point.x,point.y);
            require(hit.page==page && hit.at.paragraph==box.paragraph && hit.at.byte_offset==0,"Repeated hit did not map to source");
        }
    }
    require(source_cells==26 && repeated_cells==8 && body_rows.size()==11 && d.snapshot()==state,"Layout duplicated source cells or mutated the graph");
    const auto paragraph=find_story(*state,owners[0]).blocks.front().id;
    const auto selection=selection_boxes(out,{{{paragraph,0}},{{paragraph,8}}}); require(selection.size()==3,"Header source selection did not cover its visual occurrences");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer;
    renderer.write_pdf(out,directory/"repeated-headers.pdf");
    for(std::size_t page=0;page<out.pages.size();++page) {
        const auto image=renderer.rasterize(out,page,0,0,480,280,96./1440); std::ofstream ppm(directory/("page-"+std::to_string(page)+".ppm"),std::ios::binary);
        ppm<<"P6\n480 280\n255\n"; ppm.write(reinterpret_cast<const char*>(image.rgb.data()),static_cast<std::streamsize>(image.rgb.size()));
    }
    // Merged, rotated and nested header contents keep the same source geometry.
    ObjectId nested=0; ParagraphId nested_text=0;
    d.edit("Complex header",[&](Edit& e) {
        e.set_cell_text_direction(owners[0],CellTextDirection::clockwise);
        e.merge_table_cells(id,{1,0,1,2}); nested=e.insert_table(owners[1],0,1,1);
        const auto cell=find_table(e.state(),nested).cells[0]; e.set_cell_margins(cell,{0,0,0,0});
        nested_text=find_story(e.state(),cell).blocks.front().id; e.insert({nested_text,0},"Nested");
    });
    const auto complex=layout_document(d.snapshot(),fonts); require(complex.pages.size()==3,"Complex header changed fixed row pagination");
    for(std::size_t page=0;page<3;++page) {
        bool rotated=false,child=false;
        for(const auto& box:complex.pages[page].lines) {
            if(box.paragraph==nested_text) { child=true; require(box.repeated==(page>0),"Nested header lost occurrence identity"); }
            if(box.paragraph==paragraph && !rotated) {
                rotated=true; require(box.rotation.direction==CellTextDirection::clockwise,"Header copy lost rotation");
                const auto point=line_point(box,box.carets[0].x,box.top+box.height/2); const auto hit=hit_test(complex,page,point.x,point.y);
                require(hit.at.paragraph==paragraph && hit.page==page,"Rotated header copy lost inverse hit geometry");
            }
        }
        require(rotated && child,"Complex header source was omitted from a page");
    }
    d.undo();
    // A separate leading paragraph must not orphan the table header.
    Document orphan; ObjectId other=0; orphan.edit("Header after text",[&](Edit& e) { e.set_page({7200,4200,300,300,300,300}); auto style=find_paragraph(e.state(),1).style; style.layout.space_after=2500; e.set_style(1,style); other=e.insert_table(body_story,1,3,1); e.set_table_header_rows(other,1); for(std::size_t r=0;r<3;++r) e.set_table_row_height(other,r,{RowHeightRule::exact,600}); });
    const auto moved=layout_document(orphan.snapshot(),fonts); require(moved.pages[0].cells.empty() && moved.pages[1].rows[0].row==0 && moved.pages[1].rows[1].row==1,"Header orphaned at the end of a page");
    Document chained; ParagraphId introduction=0;
    chained.edit("Keep introduction with headers",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); auto style=find_paragraph(e.state(),1).style; style.layout.space_after=2200; e.set_style(1,style);
        introduction=e.append_paragraph(body_story,"Introduction"); style=find_paragraph(e.state(),introduction).style; style.layout.keep_with_next=true; e.set_style(introduction,style);
        const auto t=e.insert_table(body_story,2,3,1); e.set_table_header_rows(t,2); for(std::size_t r=0;r<3;++r) e.set_table_row_height(t,r,{RowHeightRule::exact,600});
    });
    const auto kept=layout_document(chained.snapshot(),fonts);
    require(kept.pages.size()==2 && std::none_of(kept.pages[0].lines.begin(),kept.pages[0].lines.end(),[&](const auto& line) { return line.paragraph==introduction; }),"Keep-with-next introduction detached from the complete header/data reservation");
    orphan.edit("All rows are headers",[&](Edit& e) { e.set_table_header_rows(other,3); });
    const auto all=layout_document(orphan.snapshot(),fonts); require(all.pages.size()==2 && all.pages[1].rows.size()==3 && !all.pages[1].rows.back().repeated,"All-header table did not stay together");
    // A fitting table can move whole; an oversized table must still make progress.
    orphan.edit("Ordinary row flow",[&](Edit& e) {
        auto style=find_paragraph(e.state(),1).style; style.layout.space_after=1800; e.set_style(1,style); e.set_table_header_rows(other,0);
        const auto cells=find_table(e.state(),other).cells;
        for(std::size_t row=0;row<3;++row) e.insert({find_story(e.state(),cells[row]).blocks.front().id,0},"KeptRow"+std::to_string(row));
    });
    const auto divided=layout_document(orphan.snapshot(),fonts); require(divided.pages[0].rows.size()==2,"Keep fixture does not distinguish ordinary row flow");
    orphan.edit("Keep fitting table",[&](Edit& e) { auto p=find_table(e.state(),other).properties; p.keep_together=true; e.set_table_properties(other,p); });
    const auto held=layout_document(orphan.snapshot(),fonts); require(held.pages[0].rows.empty() && held.pages[1].rows.size()==3,"Fitting kept table did not move whole"); renderer.write_pdf(held,directory/"kept-table.pdf");
    chained.edit("Keep intro with whole table",[&](Edit& e) { const auto t=e.state().tables[0].id; e.set_table_header_rows(t,0); auto p=find_table(e.state(),t).properties; p.keep_together=true; e.set_table_properties(t,p); });
    const auto chain=layout_document(chained.snapshot(),fonts); require(std::none_of(chain.pages[0].lines.begin(),chain.pages[0].lines.end(),[&](const auto& line) { return line.paragraph==introduction; }),"Introduction detached from a whole kept table");
    d.edit("Keep oversized table",[&](Edit& e) { auto p=find_table(e.state(),id).properties; p.keep_together=true; e.set_table_properties(id,p); });
    const auto flowing=layout_document(d.snapshot(),fonts); require(flowing.pages.size()==3 && flowing.pages[1].rows[0].repeated,"Oversized kept table did not paginate with headers"); renderer.write_pdf(flowing,directory/"flowing-table.pdf");
    d.edit("Impossible header reservation",[&](Edit& e) { e.set_table_row_height(id,0,{RowHeightRule::exact,3300}); }); bool rejected=false;
    try { (void)layout_document(d.snapshot(),fonts); } catch(const std::invalid_argument&) { rejected=true; } require(rejected,"Impossible header/data fit was silently truncated or looped");
    std::cout<<"PASS repeated multirow headers, source ownership, hit/selection, style/borders and orphan guards\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
