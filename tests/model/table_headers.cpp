// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace { void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); } }
// Header metadata follows logical source rows through topology/history edits.
int main() {
 try {
    auto d=std::make_shared<Document>(); TextEditor view(d); const auto id=view.insert_table(5,2); const auto cells=find_table(*d->snapshot(),id).cells;
    d->edit("Header prefix",[&](Edit& e) { e.set_table_header_rows(id,2); }); const auto first=d->snapshot();
    d->edit("Same prefix",[&](Edit& e) { e.set_table_header_rows(id,2); }); require(d->snapshot()==first,"Equal header count authored a revision");
    for(int failure=0;failure<2;++failure) {
        bool rejected=false; const auto before=d->snapshot();
        try { d->edit("Invalid prefix",[&](Edit& e) { if(!failure) e.set_table_header_rows(id,6); else e.merge_table_cells(id,{1,0,2,1}); }); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && d->snapshot()==before,"Invalid/crossing header escaped atomic rejection");
    }
    d->edit("Inside header merge",[&](Edit& e) { e.merge_table_cells(id,{0,0,2,1}); }); require(find_table(*d->snapshot(),id).header_rows==2,"Header merge lost prefix"); d->undo();
    d->edit("Insert header",[&](Edit& e) { e.insert_table_row(id,1); }); require(find_table(*d->snapshot(),id).header_rows==3,"Inserted header row lost membership");
    d->edit("Remove header",[&](Edit& e) { e.remove_table_row(id,1); }); require(find_table(*d->snapshot(),id).header_rows==2,"Removed header count incorrect");
    d->edit("Insert data",[&](Edit& e) { e.insert_table_row(id,2); }); require(find_table(*d->snapshot(),id).header_rows==2,"Boundary insertion unexpectedly became a header"); d->undo();
    ObjectId lower=0;
    d->edit("Split data",[&](Edit& e) { lower=e.split_table(id,3); }); require(find_table(*d->snapshot(),id).header_rows==2 && !find_table(*d->snapshot(),lower).header_rows,"Data split assigned wrong prefixes");
    d->edit("Join data",[&](Edit& e) { e.join_tables(id); }); require(find_table(*d->snapshot(),id).header_rows==2,"Data join lost prefix");
    d->edit("Split header",[&](Edit& e) { lower=e.split_table(id,1); }); require(find_table(*d->snapshot(),id).header_rows==1 && find_table(*d->snapshot(),lower).header_rows==1,"Header split lost contiguous membership");
    d->edit("Join header",[&](Edit& e) { e.join_tables(id); }); require(find_table(*d->snapshot(),id).header_rows==2,"Header join did not combine prefix");
    d->edit("Refine",[&](Edit& e) { e.split_table_cell(id,cells[0],2,1); }); require(find_table(*d->snapshot(),id).header_rows==4,"Refinement did not scale prefix"); d->undo();
    d->edit("Independent header table",[&](Edit& e) { const auto other=e.insert_table(body_story,find_story(e.state(),body_story).blocks.size(),1,2); e.set_table_header_rows(other,1); });
    require(!table_join_candidate(*d->snapshot(),id),"Join would silently demote an independent lower header");
    d->undo(); d->edit("Clear prefix",[&](Edit& e) { e.set_table_header_rows(id,0); }); require(!find_table(*d->snapshot(),id).header_rows,"Header clear failed"); d->undo(); require(find_table(*d->snapshot(),id).header_rows==2,"Header Undo failed");
    auto props=find_table(*d->snapshot(),id).properties; props.keep_together=true;
    d->edit("Keep table",[&](Edit& e) { e.set_table_properties(id,props); }); const auto kept=d->snapshot();
    d->edit("Same keep rule",[&](Edit& e) { e.set_table_properties(id,props); }); require(d->snapshot()==kept,"Equal keep rule authored history");
    d->edit("Split kept table",[&](Edit& e) { lower=e.split_table(id,3); });
    require(find_table(*d->snapshot(),id).properties.keep_together && find_table(*d->snapshot(),lower).properties.keep_together,"Split lost keep-together rule");
    d->edit("Join kept table",[&](Edit& e) { e.join_tables(id); }); require(find_table(*d->snapshot(),id).properties.keep_together,"Join lost keep-together rule");
    d->undo(); d->undo(); d->undo(); require(!find_table(*d->snapshot(),id).properties.keep_together,"Keep-together Undo failed");
    std::cout<<"PASS header prefix, no-op/rollback, bands, merge/refine, split/join and history\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
