// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <turjan/fields.h>
#include <algorithm>
#include <iostream>
#include <random>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
ParagraphId paragraph(const Snapshot& s,StoryId cell) { return find_story(*s,cell).blocks.front().id; }
}
// Synthetic complete ownership/history cases, without GUI, clipboard or user files.
int main() {
 try {
    auto doc=std::make_shared<Document>(); TextEditor editor(doc),other(doc);
    const auto id=editor.insert_table(3,3); const auto original=find_table(*doc->snapshot(),id);
    doc->edit("Label",[&](Edit& e) { for(std::size_t n=0;n<original.cells.size();++n) e.insert({paragraph(doc->snapshot(),original.cells[n]),0},"C"+std::to_string(n)); });
    const auto source=doc->snapshot(); const auto first=paragraph(source,original.cells[0]),last=paragraph(source,original.cells[4]);
    auto tracked=doc->track({{{last,1}},{{last,2}}});
    other.select({{{last,0}},{{last,2}}});
    BookmarkId bookmark=0; FieldId reference=0;
    doc->edit("Reference",[&](Edit& e) { bookmark=e.add_bookmark("kept",{{{last,0}},{{last,2}}}); reference=e.add_field(FieldKind::bookmark_text,{{1,0}},bookmark); });
    const auto frozen=doc->snapshot();
    editor.select_cells(id,original.cells[0],original.cells[4]); editor.merge_cells();
    const auto merged=doc->snapshot(); const auto& table=find_table(*merged,id);
    require(table.cells.size()==6 && table_cell_at(table,1,1)==original.cells[0],"Rectangular merge did not replace coverage with one owner");
    require(table_cell_address(table,original.cells[0])==TableCellAddress{0,0,2,2},"Merged extent missing");
    require(find_story(*merged,original.cells[0]).blocks.size()==4 && paragraph_story(*merged,last)==original.cells[0],"Merge lost content order/identity");
    require(tracked.value().first.position.paragraph==last && tracked.value().first.position.byte_offset==1 && other.selected_text()=="C4","Independent tracked text was lost by content movement");
    require(evaluate_field(*merged,reference).text=="C4","Merge changed the referenced text");
    require(merged->bookmarks.back().id==bookmark && paragraph_story(*frozen,last)==original.cells[4],"Merge changed reference IDs or frozen ownership");
    require(editor.table_selection()->rows==2 && editor.table_selection()->columns==2,"Merged selection did not resolve its complete span");
    require(editor.selected_text()=="\"C0\nC1\nC3\nC4\"\t\n\t","Covered coordinates duplicated merged text in TSV");
    require(table_rectangle(table,{1,1,1,2})==TableCellAddress{0,0,2,3},"Partial-span rectangle did not close over complete cells");
    editor.select({{{first,0}},{{first,0}}}); require(editor.move_cell(1),"Tab did not leave merged owner");
    require(paragraph_story(*doc->snapshot(),editor.selection().last.position.paragraph)==original.cells[2],"Tab visited a covered grid position twice");
    editor.select_cells(id,original.cells[0],original.cells[0]);
    editor.split_cell(2,2); const auto split=doc->snapshot();
    require(find_table(*split,id).cells.size()==9 && find_table(*split,id).spans.empty(),"Split did not restore unit-grid coverage");
    require(find_story(*split,original.cells[0]).blocks.size()==4 && find_paragraph(*split,first).text=="C0","Split distributed/dropped source contents unexpectedly");
    doc->undo(); require(find_table(*doc->snapshot(),id).spans==table.spans,"Split Undo lost exact spans");
    doc->undo(); require(find_table(*doc->snapshot(),id).cells==original.cells && paragraph_story(*doc->snapshot(),last)==original.cells[4],"Merge Undo lost original owners");
    doc->redo(); doc->redo(); doc->undo();
    const auto before_band=find_table(*doc->snapshot(),id);
    doc->edit("Crossing row",[&](Edit& e) { e.insert_table_row(id,1); });
    require(table_cell_address(find_table(*doc->snapshot(),id),original.cells[0])->rows==3,"Inserted band did not expand crossing span");
    doc->edit("Remove crossing row",[&](Edit& e) { e.remove_table_row(id,1); });
    require(find_table(*doc->snapshot(),id).cells==before_band.cells && find_table(*doc->snapshot(),id).spans==before_band.spans,"Crossing band removal lost coverage/owners");
    doc->edit("Crossing column",[&](Edit& e) { e.insert_table_column(id,1); });
    require(table_cell_address(find_table(*doc->snapshot(),id),original.cells[0])->columns==3,"Inserted column did not expand crossing span");
    doc->edit("Remove crossing column",[&](Edit& e) { e.remove_table_column(id,1); });
    doc->edit("Remove owner anchor row",[&](Edit& e) { e.remove_table_row(id,0); });
    require(table_cell_at(find_table(*doc->snapshot(),id),0,1)==original.cells[0] && paragraph_story(*doc->snapshot(),last)==original.cells[0],"Partial owner deletion removed surviving span contents");
    doc->undo();
    const auto current=doc->snapshot(); bool rejected=false;
    try { doc->edit("Too many subdivisions",[&](Edit& e) { e.split_table_cell(id,original.cells[0],64,64); }); } catch(const std::invalid_argument&) { rejected=true; }
    require(rejected && doc->snapshot()==current,"Invalid split published a partial draft");
    auto malformed=find_table(*current,id); malformed.spans[0].rows=0; rejected=false;
    try { validate_table_grid(malformed); } catch(const std::invalid_argument&) { rejected=true; } require(rejected,"Zero span accepted");
    malformed=find_table(*current,id); malformed.spans[1].column=0; rejected=false;
    try { validate_table_grid(malformed); } catch(const std::invalid_argument&) { rejected=true; } require(rejected,"Overlapping span accepted");
    malformed=find_table(*current,id); malformed.spans[0].columns=1; rejected=false;
    try { validate_table_grid(malformed); } catch(const std::invalid_argument&) { rejected=true; } require(rejected,"Grid hole accepted");
    // Refining a unit cell must preserve every unrelated cell's logical extent.
    auto refined=std::make_shared<Document>(); TextEditor refine(refined);
    const auto rid=refine.insert_table(2,2); const auto old=find_table(*refined->snapshot(),rid);
    refine.split_cell(2,3); const auto& rt=find_table(*refined->snapshot(),rid);
    require(rt.rows==4 && rt.columns==6 && rt.cells.size()==9,"Shared grid refinement has wrong dimensions/owner count");
    require(table_cell_address(rt,old.cells[1])==TableCellAddress{0,3,2,3},"Unrelated cell was subdivided instead of spanning refined grid");
    refined->undo(); require(find_table(*refined->snapshot(),rid).cells==old.cells,"Refinement Undo lost owners");
    // Complete owned blocks, including nested tables and attached images, move intact.
    auto nested=std::make_shared<Document>(); TextEditor nest(nested);
    const auto outer=nest.insert_table(1,2); const auto owners=find_table(*nested->snapshot(),outer).cells;
    const auto inner=nest.insert_table(1,1); nest.insert("Nested");
    const auto attached=paragraph(nested->snapshot(),owners[1]);
    nested->edit("Attachment",[&](Edit& e) { const auto anchor=e.add_bookmark("image",{{{attached,0}},{{attached,0}}}); const std::uint8_t pixel[]{1,2,3,255}; e.add_image(anchor,{},1,1,pixel); });
    const auto retained=nested->snapshot(); nest.select_cells(outer,owners[0],owners[1]); nest.merge_cells();
    require(find_table(*nested->snapshot(),inner).rows==1 && nested->snapshot()->objects[0].id==retained->objects[0].id,"Merge lost nested object ownership");
    nested->undo(); require(paragraph_story(*nested->snapshot(),attached)==owners[1],"Nested merge Undo lost cell scope");
    auto leading=std::make_shared<Document>(); TextEditor lead(leading); const auto lid=lead.insert_table(1,2);
    const auto leading_cells=find_table(*leading->snapshot(),lid).cells;
    const auto direct=paragraph(leading->snapshot(),leading_cells[0]);
    leading->edit("Leading nested block",[&](Edit& e) { e.insert_table(leading_cells[0],0,1,1); });
    const auto next=paragraph(leading->snapshot(),leading_cells[1]); lead.select({{{next,0}},{{next,0}}});
    require(lead.move_cell(-1) && lead.selection().last.position.paragraph==direct,"Tab into a leading nested block did not resolve direct text");
    lead.select_all(); require(lead.table_selection() && lead.table_selection()->table==lid && lead.selected_text().find('\n')!=std::string::npos,"Nested-cell Select All did not use structural ownership");
    lead.select_all(); require(lead.table_selection()->columns==2 && lead.selected_text().find('\t')!=std::string::npos,"Repeated Select All did not expand to the table");
    auto mixed=std::make_shared<Document>(); TextEditor mixed_editor(mixed); const auto mid=mixed_editor.insert_table(4,4);
    std::mt19937 random(241204); unsigned accepted=0;
    for(int step=0;step<120;++step) {
        const auto before=mixed->snapshot(); const auto grid=find_table(*before,mid); const auto op=random()%4;
        try {
            mixed->edit("Mixed grid operation",[&](Edit& e) {
                if(op==0) { const auto r=random()%grid.rows,c=random()%grid.columns; e.merge_table_cells(mid,{r,c,1+random()%(grid.rows-r),1+random()%(grid.columns-c)}); }
                if(op==1 && grid.rows<=8 && grid.columns<=8) e.split_table_cell(mid,grid.cells[random()%grid.cells.size()],1+random()%2,1+random()%2);
                if(op==2) { if(grid.rows<8) e.insert_table_row(mid,random()%(grid.rows+1)); else e.remove_table_row(mid,random()%grid.rows); }
                if(op==3) { if(grid.columns>1) e.remove_table_column(mid,random()%grid.columns); else e.insert_table_column(mid,0); }
            });
        } catch(const std::invalid_argument&) { require(mixed->snapshot()==before,"Rejected mixed operation published state"); }
        validate_structure(*mixed->snapshot());
        if(mixed->snapshot()!=before) {
            ++accepted; const auto after=find_table(*mixed->snapshot(),mid);
            mixed->undo(); require(find_table(*mixed->snapshot(),mid).cells==grid.cells && find_table(*mixed->snapshot(),mid).spans==grid.spans,"Mixed-operation Undo lost coverage");
            mixed->redo(); require(find_table(*mixed->snapshot(),mid).cells==after.cells && find_table(*mixed->snapshot(),mid).spans==after.spans,"Mixed-operation Redo lost coverage");
        }
    }
    require(accepted>30,"Mixed-operation campaign did not exercise enough mutations");
    std::cout<<"PASS merged coverage, split/refinement, bands, references, nested ownership and history\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
