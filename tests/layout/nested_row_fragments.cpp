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
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
// Every ancestor opts in; the deepest row contains real UTF-8 lines, not a
// synthetic minimum height. A third level and a connected span use the same path.
void fixture(Document& document,int depth,bool span,ObjectId& deepest,ParagraphId& text,std::vector<ObjectId>& tables,bool outer_span=false,int lines=60) {
    document.edit("Nested tall row",[&](Edit& edit) {
        edit.set_page({depth==3 ? 14400 : 7200,4200,300,300,300,300}); StoryId owner=body_story;
        for(int level=0;level<depth;++level) {
            const bool spanning=(span && level==depth-1) || (outer_span && level==0);
            const auto table=edit.insert_table(owner,1,spanning ? 3 : 2,2); tables.push_back(table);
            const auto cells=find_table(edit.state(),table).cells;
            edit.set_table_header_rows(table,1); edit.set_table_row_height(table,0,{RowHeightRule::exact,600});
            edit.set_table_row_height(table,1,{RowHeightRule::automatic,0,true});
            auto properties=find_table(edit.state(),table).properties;
            properties.cell_margins={80,100,100,80}; edit.set_table_properties(table,properties);
            edit.insert({find_story(edit.state(),cells[0]).blocks.front().id,0},"Header"+std::to_string(level));
            owner=cells[2]; deepest=table;
            if(level+1==depth) {
                text=find_story(edit.state(),owner).blocks.front().id;
                std::string value;
                for(int line=0;line<lines;++line) value+="Line"+std::to_string(100+line)+" caf\xc3\xa9\n";
                value+="FinalText"; edit.insert({text,0},value);
            }
            if(spanning) { edit.set_table_row_height(table,2,{RowHeightRule::automatic,0,true}); edit.merge_table_cells(table,{1,0,2,1}); }
        }
    });
}
// Source bytes, headers, clipping, hit testing and logical heights are checked
// independently of the fragment planner; no test-only engine API is involved.
LayoutResult check(Document& document,const std::vector<FontBinding>& fonts,ParagraphId text,const std::vector<ObjectId>& tables) {
    const auto source=document.snapshot(); auto layout=layout_document(source,fonts);
    require(layout.pages.size()>3 && layout.issues.empty() && document.snapshot()==source,"Nested tall row failed or changed source");
    if(tables.size()==2) require(std::any_of(layout.pages[0].lines.begin(),layout.pages[0].lines.end(),[&](const auto& line) { return line.paragraph==text && !line.runs.empty(); }),"Feasible first nested text was needlessly postponed to another page");
    std::map<std::size_t,unsigned> bytes; std::size_t continued=0,hits=0;
    for(std::size_t page=0;page<layout.pages.size();++page) {
        const auto& geometry=layout.pages[page];
        for(const auto& row:geometry.rows) {
            require(row.top>=300-.001 && row.top+row.height<=3900+.001,"Nested fragment escaped page body");
            if(row.continues_before) ++continued;
        }
        for(const auto& cell:geometry.cells) {
            const auto bounds=visible_vertical_bounds(cell);
            require(bounds.top<=cell.top+.001 && bounds.bottom>=cell.top+cell.height-.001,"Nested fragment was ancestor-clipped");
        }
        for(const auto table:tables) {
            const auto header=find_story(*source,find_table(*source,table).cells[0]).blocks.front().id;
            const auto rows=std::count_if(geometry.rows.begin(),geometry.rows.end(),[&](const auto& row) { return row.table==table && row.row>0; });
            if(rows) require(std::count_if(geometry.lines.begin(),geometry.lines.end(),[&](const auto& line) { return line.paragraph==header && !line.runs.empty(); })==1,"Nested header missing or duplicated");
        }
        for(const auto& line:geometry.lines) if(line.paragraph==text && !line.runs.empty()) {
            require(!line.repeated,"Data text marked as repeated header");
            for(auto offset=line.first;offset<line.last;++offset) ++bytes[offset];
            const auto point=line_point(line,line.carets.front().x+1,line.top+line.height/2);
            const auto hit=hit_test(layout,page,point.x,point.y);
            require(hit.at.paragraph==text && hit.at.byte_offset>=line.first && hit.at.byte_offset<=line.last,"Nested fragment hit lost canonical source"); ++hits;
        }
    }
    const auto& value=find_paragraph(*source,text).text;
    for(std::size_t offset=0;offset<value.size();++offset) if(value[offset]!='\n') require(bytes[offset]==1,"Nested source byte missing or duplicated");
    require(continued && hits>=61,"Fixture did not exercise child continuations");
    const auto boxes=selection_boxes(layout,{{{text,0}},{{text,value.size()}}}); require(boxes.size()>=61,"Nested text selection omitted fragments");
    for(const auto table:tables) {
        const auto heights=table_row_heights(layout,table);
        require(heights.size()==find_table(*source,table).rows && heights[1]>3600,"Nested logical source height was replaced by physical height");
    }
    return layout;
}
}
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer;
    for(int profile=0;profile<4;++profile) {
        Document document; ObjectId deepest=0; ParagraphId text=0; std::vector<ObjectId> tables;
        fixture(document,profile==1 ? 3 : 2,profile==2,deepest,text,tables,profile==3);
        const auto layout=check(document,fonts,text,tables); renderer.write_pdf(layout,directory/("nested-tall-"+std::to_string(profile)+".pdf"));
        if(profile==0) {
            const auto rgb=renderer.rasterize(layout,1,0,0,480,280,96./1440); std::ofstream ppm(directory/"page-1.ppm",std::ios::binary);
            ppm<<"P6\n480 280\n255\n"; ppm.write(reinterpret_cast<const char*>(rgb.rgb.data()),static_cast<std::streamsize>(rgb.rgb.size()));
        }
        const auto original=find_paragraph(*document.snapshot(),text).text;
        document.edit("Edit continued source",[&](Edit& edit) { edit.insert({text,original.find("Line130")},"EDIT"); });
        (void)check(document,fonts,text,tables); document.undo();
        require(find_paragraph(*document.snapshot(),text).text==original,"Undo lost nested source");
        const auto restored=check(document,fonts,text,tables); require(restored.pages[1].cells==layout.pages[1].cells,"Undo changed nested fragment geometry");
        for(int guard=0;guard<3;++guard) {
            document.edit("Unsupported nested row",[&](Edit& edit) {
                if(guard==0) edit.set_table_row_height(deepest,1,{RowHeightRule::automatic,0,false});
                if(guard==1) edit.set_table_row_height(deepest,1,{RowHeightRule::exact,12000,true});
                if(guard==2) edit.set_table_row_height(deepest,0,{RowHeightRule::exact,4000});
            });
            const auto state=document.snapshot(); bool failed=false;
            try { (void)layout_document(state,fonts); } catch(const std::invalid_argument&) { failed=true; }
            require(failed && document.snapshot()==state,"Unsupported nested row silently clipped or mutated source"); document.undo();
        }
        std::stop_source cancelled; cancelled.request_stop(); bool stopped=false;
        try { (void)layout_document(document.snapshot(),fonts,{},cancelled.get_token()); } catch(const LayoutCancelled&) { stopped=true; }
        require(stopped,"Nested layout ignored cancellation");
    }
    Document stress; ObjectId deepest=0; ParagraphId text=0; std::vector<ObjectId> tables;
    fixture(stress,2,true,deepest,text,tables,false,600);
    const auto large=check(stress,fonts,text,tables); require(large.pages.size()>50,"Nested stress did not cross enough pages");
    std::cout<<"PASS recursive nested tall rows, connected child span, source conservation, headers, hit/selection, edit/Undo and guards\n";
    return 0;
 } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
