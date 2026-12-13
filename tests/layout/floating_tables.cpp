// SPDX-License-Identifier: LGPL-3.0-or-later
#include "layout_compare.h"
#include "../../src/checkpoint_codec.h"
#include <turjan/layout_session.h>
#include <turjan/docx.h>
#include <fstream>
#include <iostream>
#include <algorithm>
using namespace turjan;
namespace {
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
// Every body glyph band must avoid the real floating cell rectangle. Do not
// mistake a rendered screenshot or cached layout for independent source proof.
void clear_body(const LayoutResult& result,ObjectId table) {
    std::size_t cells=0,borders=0;
    for(const auto& page:result.pages) {
        borders+=page.borders.size();
        for(const auto& cell:page.cells) if(cell.table==table) {
            ++cells;
            for(const auto& line:page.lines) if(line.story==body_story && line.width>0)
                require(line.top+line.height<=cell.top+.001 || line.top>=cell.top+cell.height-.001 || line.left+line.width<=cell.left+.001 || line.left>=cell.left+cell.width-.001,"Body text overlaps floating table");
        }
    }
    require(cells==4 && borders>0,"Floating table lost cells/borders");
}
}
int main(int argc,char** argv) {
 try {
    require(argc==2,"Supply explicit pinned font");std::ifstream input(argv[1],std::ios::binary);
    std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    auto document=std::make_shared<Document>();ObjectId table=0;ParagraphId target=0;
    document->edit("Fixture",[&](Edit& edit) {
        auto page=edit.state().page;page.width=7200;page.height=10000;page.margin_left=page.margin_right=page.margin_top=page.margin_bottom=600;edit.set_page(page);
        edit.insert({1,0},"Body text before the table. A stable paragraph anchor.");
        table=edit.insert_table(body_story,1,2,2);edit.set_table_column_widths(table,{1800,1800});
        for(auto cell:find_table(edit.state(),table).cells) {
            const auto paragraph=find_story(edit.state(),cell).blocks.front().id;edit.insert({paragraph,0},"Cell text");
        }
        target=edit.append_paragraph("Body words flow beside the floating table and continue below it. More words make the paragraph wrap onto several lines beside its actual cell geometry.");
        for(int n=0;n<12;++n) edit.append_paragraph("Another paragraph with a sufficiently long line of ordinary text to wrap around the table rectangle.");
    });
    const auto original=document->checkpoint();const auto original_cells=find_table(*original.state,table).cells;
    TablePlacement placement{0,500,120,60,120,60};
    document->edit("Float",[&](Edit& edit) {edit.move_table(table,target,placement);});
    const auto floated=document->checkpoint();clear_body(layout_document(floated.state,fonts),table);
    const auto encoded=typelior::encode_checkpoint(floated);const auto recovered=typelior::decode_checkpoint(encoded);
    require(typelior::encode_checkpoint(recovered)==encoded,"Floating checkpoint changed on roundtrip");
    require(find_table(*recovered.state,table).properties.placement==placement,"Recovery lost floating placement");
    // Reanchor across a real paragraph boundary, including a leading table in
    // OOXML. The paragraph registry is not the body's source block order.
    Document reordered(floated);const auto blocks=find_story(*floated.state,body_story).blocks;
    reordered.edit("Move before first paragraph",[&](Edit& edit) {edit.move_table(table,1,placement);});
    require(find_story(*reordered.snapshot(),body_story).blocks.front()==Block{BlockKind::table,table},"Moving did not reorder the real body block");
    require(find_table(*reordered.snapshot(),table).cells==original_cells,"Reanchoring replaced cell owners");
    clear_body(layout_document(reordered.snapshot(),fonts),table);
    const auto leading=import_docx(export_docx(reordered.snapshot()).bytes);
    require(find_story(*leading.checkpoint.state,body_story).blocks.front().kind==BlockKind::table,"DOCX lost leading table source order");
    clear_body(layout_document(leading.checkpoint.state,fonts),leading.checkpoint.state->tables.front().id);
    require(reordered.undo() && find_story(*reordered.snapshot(),body_story).blocks==blocks,"Reanchor Undo lost source order");
    const auto exported=export_docx(floated.state);const auto imported=import_docx(exported.bytes);
    require(exported.issues.empty(),"Unexpected floating DOCX export normalization");
    require(imported.checkpoint.state->tables.size()==1,"DOCX replaced real table with another object");
    const auto& imported_table=imported.checkpoint.state->tables.front();
    require(imported_table.properties.placement==placement && imported_table.column_widths==std::vector<Twips>{1800,1800},"DOCX lost floating geometry");
    clear_body(layout_document(imported.checkpoint.state,fonts),imported_table.id);
    auto corrupt=encoded;corrupt.push_back(0);bool rejected=false;try {(void)typelior::decode_checkpoint(corrupt);} catch(const std::invalid_argument&) {rejected=true;}require(rejected,"Trailing v39 data accepted");
    require(document->undo(),"Move Undo absent");require(find_table(*document->snapshot(),table).properties.placement==std::nullopt && find_table(*document->snapshot(),table).cells==original_cells,"Move Undo lost original table");
    require(document->redo(),"Move Redo absent");
    // Full-width tables displace text vertically instead of painting over it.
    document->edit("Full width",[&](Edit& edit) {edit.set_table_column_widths(table,{3000,3000});});clear_body(layout_document(document->snapshot(),fonts),table);
    require(document->undo(),"Width Undo absent");
    document->edit("Move anchor page",[&](Edit& edit) {auto style=find_paragraph(edit.state(),target).style;style.layout.page_break_before=true;edit.set_style(target,style);});
    const auto later=layout_document(document->snapshot(),fonts);clear_body(later,table);
    require(later.pages.size()>1 && later.pages.front().cells.empty() && later.pages[1].cells.size()==4,"Floating table did not follow its source anchor page");
    require(document->undo(),"Anchor Undo absent");
    // Canonical cell editing and real table ownership survive floating placement.
    document->edit("Cell text",[&](Edit& edit) {edit.insert({find_story(edit.state(),original_cells[0]).blocks.front().id,0},"Edited ");});clear_body(layout_document(document->snapshot(),fonts),table);
    const auto before_bad=document->snapshot();rejected=false;
    try {document->edit("Invalid anchor",[&](Edit& edit) {edit.move_table(table,find_story(edit.state(),original_cells[0]).blocks.front().id,placement);});} catch(const std::invalid_argument&) {rejected=true;}
    require(rejected && document->snapshot()==before_bad,"Invalid move published partial source");
    auto oversized=find_table(*before_bad,table).properties;oversized.placement->y=9000;
    Document trial(document->checkpoint());trial.edit("Outside body",[&](Edit& edit) {edit.set_table_properties(table,oversized);});
    rejected=false;try {(void)layout_document(trial.snapshot(),fonts);} catch(const std::invalid_argument&) {rejected=true;}require(rejected,"Out-of-body float silently clipped");
    std::cout<<"Floating table source, wrapping, anchor pages, DOCX, recovery, Undo and rejection pass\n";
    return 0;
 } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
