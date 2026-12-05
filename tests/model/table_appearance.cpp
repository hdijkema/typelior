// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <algorithm>
#include <iostream>
using namespace turjan;
namespace { void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); } }
// Shared grid styling preserves edge pieces through structural operations, while
// cell fill follows owning stories independently of paragraphs/nested tables.
int main() {
 try {
    auto d=std::make_shared<Document>(); TextEditor view(d); const auto id=view.insert_table(2,2);
    const auto original=d->snapshot(); const auto t=find_table(*original,id);
    d->edit("Outside border",[&](Edit& edit) { edit.format_table_borders(id,{0,0,2,2},BorderScope::outside,CellBorder{BorderLine::double_line,20,0x336699}); });
    const auto outside=find_table(*d->snapshot(),id).borders; require(outside.size()==8,"Shared outside edge count incorrect");
    const auto same=d->snapshot(); d->edit("Same border",[&](Edit& edit) { edit.format_table_borders(id,{0,0,2,2},BorderScope::outside,CellBorder{BorderLine::double_line,20,0x336699}); });
    require(d->snapshot()==same,"Identical shared border authored a revision");
    d->edit("Fill and preset",[&](Edit& edit) {
        auto props=find_table(edit.state(),id).properties; props.style=TableStyle::blue; props.header_row=true; props.banded_rows=true; edit.set_table_properties(id,props);
        edit.set_cell_shading(t.cells[0],{0xffeecc,0x336699,ShadingPattern::diagonal_cross});
        edit.format_table_borders(id,{0,0,2,2},BorderScope::inside,CellBorder{BorderLine::dashed,15,0x993300});
    });
    const auto styled=find_table(*d->snapshot(),id);
    require(styled.borders.size()==12 && d->snapshot()->paragraphs==original->paragraphs,"Grid style duplicated ownership or changed paragraphs");
    d->edit("Merge",[&](Edit& edit) { edit.merge_table_cells(id,{0,0,2,2}); });
    require(find_table(*d->snapshot(),id).borders==styled.borders && find_story(*d->snapshot(),t.cells[0]).shading.pattern==ShadingPattern::diagonal_cross,"Merge lost shared edge pieces/fill");
    d->edit("Refine",[&](Edit& edit) { edit.split_table_cell(id,t.cells[0],3,3); });
    require(find_table(*d->snapshot(),id).borders.size()==36,"Refinement did not conserve physical edge pieces");
    for(auto cell:find_table(*d->snapshot(),id).cells) require(find_story(*d->snapshot(),cell).shading.pattern==ShadingPattern::diagonal_cross,"Split owner lost inherited fill");
    d->undo(); d->undo();
    d->edit("New row",[&](Edit& edit) { edit.insert_table_row(id,1); }); d->edit("Delete row",[&](Edit& edit) { edit.remove_table_row(id,1); });
    require(find_table(*d->snapshot(),id).borders==styled.borders,"Insert/delete shifted shared border ownership");
    ObjectId lower=0; d->edit("Table split",[&](Edit& edit) { lower=edit.split_table(id,1); });
    require(!find_table(*d->snapshot(),lower).borders.empty(),"Table split lost lower border pieces");
    d->edit("Join",[&](Edit& edit) { edit.join_tables(id); }); require(find_table(*d->snapshot(),id).borders==styled.borders,"Table join changed shared border pieces");
    for(int failure=0;failure<3;++failure) {
        const auto before=d->snapshot(); bool rejected=false;
        try { d->edit("Invalid style",[&](Edit& edit) {
            if(failure==0) edit.set_cell_shading(t.cells[0],{0x2000000,0,ShadingPattern::clear});
            if(failure==1) edit.set_cell_shading(body_story,{});
            if(failure==2) edit.format_table_borders(id,{0,0,2,2},BorderScope::all,CellBorder{BorderLine::solid,0,0});
        }); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && d->snapshot()==before,"Invalid style escaped rollback");
    }
    d->edit("Reset shared borders",[&](Edit& edit) { edit.format_table_borders(id,{0,0,2,2},BorderScope::all,{}); }); require(find_table(*d->snapshot(),id).borders.empty(),"Reset left redundant segment overrides");
    d->edit("Visual RTL border",[&](Edit& edit) {
        auto props=find_table(edit.state(),id).properties; props.right_to_left=true; edit.set_table_properties(id,props);
        edit.format_table_borders(id,{0,0,2,2},BorderScope::left,CellBorder{BorderLine::solid,10,0x336699});
    });
    require(find_table(*d->snapshot(),id).borders.size()==2,"RTL left border scope incorrect");
    for(const auto& edge:find_table(*d->snapshot(),id).borders) require(!edge.horizontal && edge.column==2,"RTL border side did not follow visual left");
    d->edit("Vertical owner",[&](Edit& edit) { edit.set_cell_text_direction(t.cells[0],CellTextDirection::clockwise); });
    const auto rotated=d->snapshot();
    d->edit("Same direction",[&](Edit& edit) { edit.set_cell_text_direction(t.cells[0],CellTextDirection::clockwise); });
    require(d->snapshot()==rotated,"Same cell direction authored a revision");
    d->edit("Direction inheritance",[&](Edit& edit) { edit.split_table_cell(id,t.cells[0],1,2); });
    require(find_story(*d->snapshot(),find_table(*d->snapshot(),id).cells[1]).text_direction==CellTextDirection::clockwise,"Refined cell did not inherit orientation");
    d->undo(); d->undo(); require(find_story(*d->snapshot(),t.cells[0]).text_direction==CellTextDirection::horizontal,"Direction Undo failed");
    for(auto invalid:{CellTextDirection(3),CellTextDirection(-1)}) {
        const auto before=d->snapshot(); bool rejected=false;
        try { d->edit("Invalid direction",[&](Edit& edit) { edit.set_cell_text_direction(t.cells[0],invalid); }); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && d->snapshot()==before,"Invalid direction escaped rollback");
    }
    std::cout<<"PASS shared borders, presets, shading, merge/refine/bands/split/join and rollback\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
