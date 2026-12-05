// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
template<class F> void reject(Document& d,F action) {
    const auto old=d.snapshot(); bool failed=false;
    try { d.edit("Invalid heights",action); } catch(const std::exception&) { failed=true; }
    require(failed && d.snapshot()==old,"Invalid height published a revision");
}
}
// Canonical logical rows survive topology edits and independent view history.
int main() {
 try {
    auto d=std::make_shared<Document>(); TextEditor a(d),b(d);
    require(!a.row_height(),"Body has row height");
    const auto id=a.insert_table(3,2); const auto t=find_table(*d->snapshot(),id);
    const auto initial=d->snapshot(); a.set_row_height({}); require(d->snapshot()==initial,"Auto no-op changed state");
    a.select_cells(id,t.cells[0],t.cells[3]); b.select_cells(id,t.cells[2],t.cells[2]);
    a.set_row_height({RowHeightRule::minimum,720});
    require(b.row_height()==TableRowHeight{RowHeightRule::minimum,720},"Independent editor missed row property");
    const auto minimum=d->snapshot(); a.set_row_height({RowHeightRule::minimum,720}); require(d->snapshot()==minimum,"Repeated height changed history");
    b.set_row_height({RowHeightRule::exact,400}); require(!a.row_height(),"Mixed row heights reported uniform");
    d->undo(); require(a.row_height()==TableRowHeight{RowHeightRule::minimum,720},"Height Undo lost scope");
    d->redo();
    reject(*d,[&](Edit& e) { e.set_table_row_height(id,0,{RowHeightRule::exact,0}); });
    reject(*d,[&](Edit& e) { e.set_table_row_height(id,0,{RowHeightRule::automatic,1}); });
    reject(*d,[&](Edit& e) { e.set_table_row_height(id,0,{static_cast<RowHeightRule>(8),100}); });
    reject(*d,[&](Edit& e) { e.set_table_row_height(id,3,{RowHeightRule::exact,100}); });
    d->edit("Allow continuation",[&](Edit& e) { auto h=table_row_height(find_table(e.state(),id),1); h.allow_split=true; e.set_table_row_height(id,1,h); });
    const auto split_state=d->snapshot();
    d->edit("Same continuation",[&](Edit& e) { e.set_table_row_height(id,1,table_row_height(find_table(e.state(),id),1)); });
    require(d->snapshot()==split_state,"Row split no-op authored history");
    d->undo(); require(!table_row_height(find_table(*d->snapshot(),id),1).allow_split,"Split permission Undo failed"); d->redo();
    const auto old=find_table(*d->snapshot(),id).row_heights;
    d->edit("New row",[&](Edit& e) { e.insert_table_row(id,1); });
    require(table_row_height(find_table(*d->snapshot(),id),1)==old[1],"Inserted row did not inherit neighbor height");
    d->edit("Remove row",[&](Edit& e) { e.remove_table_row(id,1); });
    require(find_table(*d->snapshot(),id).row_heights==old,"Band delete shifted row properties");
    ObjectId lower=0;
    d->edit("Split table",[&](Edit& e) { lower=e.split_table(id,1); });
    require(table_row_height(find_table(*d->snapshot(),lower),0)==old[1],"Split lost row height");
    d->edit("Join table",[&](Edit& e) { e.join_tables(id); });
    require(find_table(*d->snapshot(),id).row_heights==old,"Join overwrote individual row heights");
    d->edit("Refine",[&](Edit& e) { e.split_table_cell(id,t.cells[0],2,1); });
    const auto refined=find_table(*d->snapshot(),id);
    require(table_row_height(refined,0).value+table_row_height(refined,1).value==old[0].value && table_row_height(refined,2).value+table_row_height(refined,3).value==old[1].value,"Refinement did not conserve authored height");
    d->undo();
    ObjectId nested=0; d->edit("Nested",[&](Edit& e) { nested=e.insert_table(t.cells[0],0,1,1); });
    a.select_cells(id,t.cells[0],t.cells.back(),TableSelectionKind::table); a.set_row_height({});
    require(find_table(*d->snapshot(),id).row_heights.empty() && find_table(*d->snapshot(),nested).row_heights.empty(),"Auto reset retained storage or changed nested rows");
    d->undo(); require(find_table(*d->snapshot(),id).row_heights==old,"Reset Undo lost authored heights");
    d->edit("Tiny exact",[&](Edit& e) { e.set_table_row_height(id,0,{RowHeightRule::exact,1}); });
    reject(*d,[&](Edit& e) { e.split_table_cell(id,t.cells[0],2,1); });
    auto invalid=std::make_shared<DocumentState>(*d->snapshot()); invalid->tables[0].row_heights.pop_back();
    bool bad=false; try { Document imported({invalid,d->checkpoint().next_id}); } catch(const std::invalid_argument&) { bad=true; }
    require(bad,"Imported row count mismatch accepted");
    std::cout<<"PASS row heights, mixed/shared history, structural inheritance and validation\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
