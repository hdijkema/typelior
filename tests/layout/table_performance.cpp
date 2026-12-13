// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <turjan/text_editor.h>
#include <turjan/layout_session.h>
#include "layout_compare.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start) { return std::chrono::duration<double,std::milli>(Clock::now()-start).count(); }
// Detached candidates must reuse only exact natural inputs. Complete cold
// geometry and resource replacement independently guard the preflight cache.
void split_preflight(const std::shared_ptr<Document>& document,ObjectId table,const std::vector<FontBinding>& fonts) {
    auto ready=[](LayoutSession& session) {
        const auto deadline=Clock::now()+std::chrono::seconds(30);
        while(!session.result() && session.error().empty() && Clock::now()<deadline) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        require(bool(session.result()),"Preflight worker failed");
    };
    LayoutSession session(document,fonts);ready(session);
    const auto source=document->checkpoint();const auto label=document->undo_label();
    Document candidate(source);const auto cell=find_table(*source.state,table).cells.front();
    candidate.edit("Private merged source",[&](Edit& edit) {edit.merge_table_cells(table,{0,0,1,2});});
    candidate.edit("Private split",[&](Edit& edit) {edit.split_table_cell(table,cell,1,2);});
    auto preview=session.preview(candidate.snapshot());
    require(preview.reused_paragraphs>0,"Detached split preflight discarded all measurements");
    typelior_test::require_same_layout(preview,layout_document(candidate.snapshot(),fonts));
    const auto paragraph=find_story(*candidate.snapshot(),cell).blocks.front().id;
    candidate.edit("Private changed inputs",[&](Edit& edit) {
        edit.insert({paragraph,0},"New preview text wraps independently. ");
        auto style=find_paragraph(edit.state(),paragraph).style;style.character.size+=20;edit.set_style(paragraph,style);
        edit.set_cell_margins(cell,{120,120,120,120});
    });
    typelior_test::require_same_layout(session.preview(candidate.snapshot()),layout_document(candidate.snapshot(),fonts));
    const auto valid=candidate.snapshot();bool rejected=false;
    try {candidate.edit("Invalid refinement",[&](Edit& edit) {edit.split_table_cell(table,cell,1,65);});}
    catch(const std::invalid_argument&) {rejected=true;}
    require(rejected && candidate.snapshot()==valid,"Invalid refinement changed candidate");
    Document oversized(candidate.checkpoint());
    oversized.edit("Unplaceable exact row",[&](Edit& edit) {edit.set_table_row_height(table,0,{RowHeightRule::exact,100000});});
    rejected=false;try {(void)session.preview(oversized.snapshot());}catch(const std::invalid_argument&) {rejected=true;}
    require(rejected,"Preflight accepted an unplaceable exact row");
    typelior_test::require_same_layout(session.preview(candidate.snapshot()),layout_document(candidate.snapshot(),fonts));
    auto replacement=fonts;const auto& face=replacement.front().faces.front();
    replacement.front().faces.front()=FontFace(face.bytes(),face.index(),face.variations(),{true,false});
    session.set_fonts(replacement);
    typelior_test::require_same_layout(session.preview(candidate.snapshot()),layout_document(candidate.snapshot(),replacement));
    ready(session);
    typelior_test::require_same_layout(session.preview(candidate.snapshot()),layout_document(candidate.snapshot(),replacement));
    require(document->snapshot()==source.state && document->checkpoint().next_id==source.next_id && document->undo_label()==label,"Preflight changed authored state/history/frontier");
}
}
// Bounded synthetic scale measurement, not an unrestricted performance claim.
// Independent views/history retain owners while fitting and style edits accumulate.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifact directory");
    std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    auto document=std::make_shared<Document>(); ObjectId id=0;
    const auto start=Clock::now();
    document->edit("1024 cell fixture",[&](Edit& edit) {
        id=edit.insert_table(body_story,1,64,16); auto props=find_table(edit.state(),id).properties;
        props.style=TableStyle::blue; props.header_row=true; props.banded_rows=true; edit.set_table_properties(id,props);
        const auto cells=find_table(edit.state(),id).cells;
        for(std::size_t n=0;n<cells.size();++n) edit.insert({find_story(edit.state(),cells[n]).blocks.front().id,0},"R"+std::to_string(n/16));
    });
    const auto fixture_ms=ms(start); const auto initial=document->snapshot(); const auto cells=find_table(*initial,id).cells;
    split_preflight(document,id,fonts);
    TextEditor first(document),second(document); first.select_cells(id,cells[0],cells[17]); second.select_cells(id,cells[1000],cells.back());
    std::vector<double> timings; LayoutResult layout;
    for(int repeat=0;repeat<3;++repeat) {
        const auto time=Clock::now(); layout=layout_document(document->snapshot(),fonts); timings.push_back(ms(time));
        std::size_t count=0; for(const auto& page:layout.pages) count+=page.cells.size(); require(count==1024,"Large layout lost cell ownership");
    }
    const auto edits=Clock::now();
    for(int iteration=0;iteration<24;++iteration) {
        document->edit("Shared table appearance",[&](Edit& edit) {
            edit.set_cell_shading(cells[iteration],{static_cast<std::uint32_t>(0xe0e0e0+iteration),0x336699,ShadingPattern::cross});
            edit.set_table_row_height(id,iteration,{RowHeightRule::minimum,720});
            edit.format_table_borders(id,{static_cast<std::size_t>(iteration),0,1,16},BorderScope::bottom,CellBorder{BorderLine::dashed,15,0x336699});
        });
        require(first.table_selection() && second.table_selection() && second.table_selection()->table==id,"Independent large-table selection lost ownership");
    }
    const auto edit_ms=ms(edits); layout=layout_document(document->snapshot(),fonts);
    for(int iteration=0;iteration<24;++iteration) document->undo();
    require(find_table(*document->snapshot(),id).borders.empty() && find_table(*document->snapshot(),id).row_heights.empty(),"Large-table Undo retained authored metadata");
    for(int iteration=0;iteration<24;++iteration) document->redo();
    require(find_table(*document->snapshot(),id).borders.size()==384,"Large-table Redo lost shared borders");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory);
    PageRenderer renderer; const auto render_start=Clock::now();
    const auto tile=renderer.rasterize(layout,0,0,0,800,600,96./1440); require(tile.rgb.size()==800*600*3,"Bounded tile changed storage");
    const auto render_ms=ms(render_start);
    std::sort(timings.begin(),timings.end()); std::ofstream report(directory/"timings.csv");
    report<<"cells,pages,fixture_ms,layout_median_ms,24_edits_ms,tile_ms,tile_bytes\n";
    report<<1024<<','<<layout.pages.size()<<','<<fixture_ms<<','<<timings[1]<<','<<edit_ms<<','<<render_ms<<','<<tile.rgb.size()<<'\n';
    std::cout<<"PASS 1024 cells, "<<layout.pages.size()<<" pages, layout median "<<timings[1]<<" ms; 24 shared-view edits "<<edit_ms<<" ms; tile "<<render_ms<<" ms\n";
    return 0;
 } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
