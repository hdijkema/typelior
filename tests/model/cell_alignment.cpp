// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <algorithm>
#include <iostream>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
template<class F> void reject(Document& document,F action) {
    const auto before=document.snapshot(); bool failed=false;
    try { document.edit("Invalid cell property",action); } catch(const std::invalid_argument&) { failed=true; }
    require(failed && document.snapshot()==before,"Invalid cell alignment published state");
}
}
// Cell properties follow stable root owners, not paragraph formatting or nested
// owners. Each mutation/no-op/rollback is observable through shared editor state.
int main() {
 try {
    auto doc=std::make_shared<Document>(); TextEditor a(doc),b(doc);
    require(!a.cell_vertical_alignment(),"Body caret acquired cell alignment");
    const auto id=a.insert_table(2,2); const auto table=find_table(*doc->snapshot(),id);
    const auto first=table.cells[0],second=table.cells[1];
    a.select_cells(id,first,first); b.select_cells(id,first,first);
    const auto original=doc->snapshot(); const auto range=a.selection();
    a.align_cells_vertically(CellVerticalAlignment::top); require(doc->snapshot()==original,"Default top authored a revision");
    a.align_cells_vertically(CellVerticalAlignment::center);
    require(b.cell_vertical_alignment()==CellVerticalAlignment::center && a.selection().first.position.paragraph==range.first.position.paragraph && a.selection().first.position.byte_offset==range.first.position.byte_offset,"Independent editor/selection lost cell formatting");
    require(doc->snapshot()->paragraphs==original->paragraphs,"Cell alignment rewrote paragraph records");
    a.select_cells(id,first,second); require(!a.cell_vertical_alignment(),"Mixed cell values were reported as uniform");
    a.align_cells_vertically(CellVerticalAlignment::bottom);
    require(a.cell_vertical_alignment()==CellVerticalAlignment::bottom,"Range formatting missed a root cell");
    doc->undo(); require(!a.cell_vertical_alignment() && b.cell_vertical_alignment()==CellVerticalAlignment::center,"Undo did not restore mixed independent values");
    doc->redo(); const auto bottom=doc->snapshot(); a.align_cells_vertically(CellVerticalAlignment::bottom);
    require(doc->snapshot()==bottom,"Repeated alignment was not a no-op");
    reject(*doc,[&](Edit& e) { e.set_cell_vertical_alignment(first,static_cast<CellVerticalAlignment>(9)); });
    reject(*doc,[&](Edit& e) { e.set_cell_vertical_alignment(body_story,CellVerticalAlignment::bottom); });
    auto bad=std::make_shared<DocumentState>(*bottom); bad->stories[0].vertical_alignment=CellVerticalAlignment::center;
    bool invalid=false; try { Document imported({bad,doc->checkpoint().next_id}); } catch(const std::invalid_argument&) { invalid=true; }
    require(invalid,"Import accepted cell formatting on body story");
    ObjectId nested=0;
    doc->edit("Nested cell",[&](Edit& e) { nested=e.insert_table(first,0,1,1); });
    const auto inner=find_table(*doc->snapshot(),nested).cells[0];
    a.select_cells(id,first,first); a.align_cells_vertically(CellVerticalAlignment::center);
    require(find_story(*doc->snapshot(),inner).vertical_alignment==CellVerticalAlignment::top,"Outer formatting recursively changed inner cells");
    a.split_cell(1,2);
    const auto split=find_table(*doc->snapshot(),id);
    require(find_story(*doc->snapshot(),table_cell_at(split,0,0)).vertical_alignment==CellVerticalAlignment::center &&
            find_story(*doc->snapshot(),table_cell_at(split,0,1)).vertical_alignment==CellVerticalAlignment::center,"New split owners did not inherit cell alignment");
    doc->undo();
    a.select_cells(id,first,first,TableSelectionKind::table); a.align_cells_vertically(CellVerticalAlignment::bottom);
    doc->edit("Inherited new band",[&](Edit& e) { e.insert_table_row(id,1); });
    for(auto cell:find_table(*doc->snapshot(),id).cells) require(find_story(*doc->snapshot(),cell).vertical_alignment==CellVerticalAlignment::bottom,"Band insertion dropped cell alignment");
    doc->undo();
    ObjectId lower=0;
    doc->edit("Table split",[&](Edit& e) { lower=e.split_table(id,1); });
    for(auto cell:find_table(*doc->snapshot(),lower).cells) require(find_story(*doc->snapshot(),cell).vertical_alignment==CellVerticalAlignment::bottom,"Table split dropped formatting");
    doc->edit("Different lower alignment",[&](Edit& e) { e.set_cell_vertical_alignment(table.cells[2],CellVerticalAlignment::top); });
    doc->edit("Join tables",[&](Edit& e) { e.join_tables(id); });
    require(find_story(*doc->snapshot(),table.cells[2]).vertical_alignment==CellVerticalAlignment::top,"Join overwrote lower cell formatting");
    a.select_cells(id,first,first); a.align_cells_vertically(CellVerticalAlignment::center);
    a.select_cells(id,first,table.cells.back()); a.merge_cells();
    require(a.cell_vertical_alignment()==CellVerticalAlignment::center,"Merge did not retain upper-left cell formatting");
    require(find_story(*doc->snapshot(),inner).vertical_alignment==CellVerticalAlignment::top,"Merge changed nested alignment");
    doc->undo(); validate_structure(*doc->snapshot());
    std::cout<<"PASS vertical cell alignment, mixed/no-op/history, nested ownership and structural inheritance\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
