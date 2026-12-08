// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace { void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); } }
// Independent physical geometry, grapheme input and vector/raster export checks.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    Document document; ObjectId id=0,nested=0; std::vector<StoryId> owners;
    document.edit("Rotated cell fixture",[&](Edit& edit) {
        edit.set_page({7200,7200,480,480,480,480}); id=edit.insert_table(body_story,1,1,3); owners=find_table(edit.state(),id).cells;
        // This fixture isolates unwrapped quarter-turn geometry; automatic
        // compact wrapping is qualified by the separate Word auto-row control.
        edit.set_table_row_height(id,0,{RowHeightRule::minimum,1600});
        for(std::size_t n=0;n<3;++n) { const auto paragraph=find_story(edit.state(),owners[n]).blocks.front().id; edit.insert({paragraph,0},"RotatedText"); edit.set_cell_text_direction(owners[n],static_cast<CellTextDirection>(n)); }
    });
    const auto layout=layout_document(document.snapshot(),fonts); PageRenderer renderer;
    require(layout.pages.size()==1,"Simple rotated cells unexpectedly paginated");
    for(std::size_t n=0;n<3;++n) {
        const auto story=owners[n]; const auto paragraph=find_story(*document.snapshot(),story).blocks.front().id;
        const auto at=std::find_if(layout.pages[0].lines.begin(),layout.pages[0].lines.end(),[&](const auto& line) { return line.paragraph==paragraph; }); require(at!=layout.pages[0].lines.end(),"Rotated line missing");
        const auto physical=line_bounds(*at); const auto ink=renderer.ink_bounds(*at); require(ink.has_value(),"Rotated glyph ink missing");
        if(n) require(physical.height>physical.width && ink->height>ink->width,"Rotated geometry stayed horizontal");
        for(std::size_t stop=0;stop<at->carets.size();++stop) {
            const auto point=line_point(*at,at->carets[stop].x,at->top+at->height/2);
            const auto inverse=inverse_line_point(*at,point.x,point.y); require(std::abs(inverse.x-at->carets[stop].x)<.001,"Quarter-turn inverse drifted");
            const auto hit=hit_test(layout,0,point.x,point.y); require(hit.at.paragraph==paragraph && hit.at.byte_offset==at->carets[stop].byte_offset,"Rotated hit/caret roundtrip changed UTF-8 position");
            const auto caret=caret_rectangle(*at,stop); require(n ? caret.width>0 && caret.height==0 : caret.width==0 && caret.height>0,"Caret did not rotate across text axis");
        }
        const auto selection=selection_boxes(layout,{{{paragraph,0}},{{paragraph,11}}}); require(!selection.empty(),"Rotated selection missing");
        if(n) require(selection.front().height>selection.front().width,"Rotated selection stayed horizontal");
    }
    const auto fitted=table_content_widths(*document.snapshot(),id,6240,fonts);
    require(fitted.size()==3 && fitted[0]>fitted[1]*1.3 && std::abs(fitted[1]-fitted[2])<=1,"Auto-fit measured rotated text along the wrong axis");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory);
    renderer.write_pdf(layout,directory/"cell-direction.pdf"); const auto image=renderer.rasterize(layout,0,0,0,480,480,96./1440);
    std::ofstream ppm(directory/"cell-direction.ppm",std::ios::binary); ppm<<"P6\n480 480\n255\n"; ppm.write(reinterpret_cast<const char*>(image.rgb.data()),static_cast<std::streamsize>(image.rgb.size()));
    std::ofstream boxes(directory/"geometry.csv");
    for(const auto& line:layout.pages[0].lines) if(line.story!=body_story) { const auto box=renderer.ink_bounds(line); if(box) boxes<<box->x<<','<<box->y<<','<<box->width<<','<<box->height<<'\n'; }
    Document centered(document.checkpoint());
    const auto centered_paragraph=find_story(*centered.snapshot(),owners[1]).blocks.front().id;
    centered.edit("Centered cell text",[&](Edit& edit) {
        auto style=find_paragraph(edit.state(),centered_paragraph).style; style.layout.alignment=Alignment::center; edit.set_style(centered_paragraph,style);
    });
    const auto centered_fit=table_content_widths(*centered.snapshot(),id,6240,fonts);
    require(centered_fit==fitted,"Centered text changed intrinsic physical widths");
    centered.edit("Centered multiline",[&](Edit& edit) { edit.insert({centered_paragraph,0},"First\n"); });
    const auto center_layout=layout_document(centered.snapshot(),fonts);
    require(table_row_heights(center_layout,id)[0]<4000,"Center alignment inflated natural rotated row height");
    std::vector<const LineBox*> columns; for(const auto& line:center_layout.pages[0].lines) if(line.paragraph==centered_paragraph) columns.push_back(&line);
    require(columns.size()==2,"Centered rotated multiline fixture lost its columns");
    const auto start=line_point(*columns[0],columns[0]->carets[0].x,columns[0]->top+columns[0]->height/2);
    const auto next=line_bounds(*columns[1]); const auto cross=hit_test(center_layout,0,next.x+next.width/2,start.y);
    require(cross.at.paragraph==centered_paragraph && cross.at.byte_offset>=6,"Centered blank inline area hit the preceding column");
    // Rotated direct text and a nested grid retain independent reading frames.
    document.edit("Nested independent direction",[&](Edit& edit) {
        nested=edit.insert_table(owners[1],1,1,1); const auto cell=find_table(edit.state(),nested).cells[0]; const auto p=find_story(edit.state(),cell).blocks.front().id; edit.insert({p,0},"NestedHorizontal");
        edit.set_table_row_height(id,0,{RowHeightRule::exact,1440});
    });
    const auto clipped=layout_document(document.snapshot(),fonts);
    for(const auto& line:clipped.pages[0].lines) if(line.story==owners[1]) { const auto caret=caret_rectangle(line,0); const auto cell=clipped.pages[0].cells[1]; require(caret.y>=cell.top && caret.y<=cell.top+cell.height,"Rotated exact-row caret escaped clipping"); }
    bool child=false; for(const auto& line:clipped.pages[0].lines) if(line.story!=body_story && find_story(*document.snapshot(),line.story).owner==nested) { require(line.rotation.direction==CellTextDirection::horizontal,"Parent rotated nested table implicitly"); child=true; } require(child,"Nested child text missing");
    // Long auto-height rotated text must wrap before it inflates an intact
    // ancestor beyond a page. This is a reduced, owned real-document regression.
    Document wrapped; ParagraphId rotated=0;
    wrapped.edit("Nested rotated wrapping",[&](Edit& edit) {
        edit.set_page({7200,7200,480,480,480,480});
        const auto outer=edit.insert_table(body_story,1,1,1);
        const auto owner=find_table(edit.state(),outer).cells.front();
        const auto inner=edit.insert_table(owner,1,1,1);
        edit.set_table_column_widths(inner,{2822});
        const auto cell=find_table(edit.state(),inner).cells.front();
        rotated=find_story(edit.state(),cell).blocks.front().id;
        edit.insert({rotated,0},"A longer passage inside a rotated nested cell must wrap into several columns and remain visible.");
        edit.set_cell_text_direction(cell,CellTextDirection::counterclockwise);
    });
    const auto frozen=wrapped.snapshot(); const auto flow=layout_document(frozen,fonts);
    require(flow.pages.size()==1 && flow.issues.empty() && wrapped.snapshot()==frozen,"Nested rotated text failed intact page layout");
    std::size_t end=0,count=0;
    for(const auto& line:flow.pages[0].lines) if(line.paragraph==rotated) {
        require(line.first==end,"Rotated wrapping skipped/repeated text"); end=line.last; ++count;
        const auto point=line_point(line,line.carets.front().x,line.top+line.height/2);
        const auto hit=hit_test(flow,0,point.x,point.y);
        require(hit.at.paragraph==rotated,"Wrapped rotated hit lost the paragraph");
    }
    require(count>1 && end==find_paragraph(*frozen,rotated).text.size(),"Rotated wrapping lost the text tail");
    renderer.write_pdf(flow,directory/"nested-rotated-wrapped.pdf");
    std::cout<<"PASS cell directions, inverse hit/caret/selection, nested isolation, exact rows and output\n"; return 0;
 } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
