// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
#include <limits>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
}
// Core-only structural selections, clear/replace, history and independent views.
int main() {
    try {
        auto document=std::make_shared<Document>(); TextEditor editor(document),other(document);
        const auto id=editor.insert_table(3,3); const auto cells=find_table(*document->snapshot(),id).cells;
        {
            const auto stable=document->snapshot(); const auto& grid=find_table(*stable,id);
            for(std::size_t row=0;row<3;++row) for(std::size_t column=0;column<3;++column) {
                const auto cell=table_cell_at(grid,row,column);
                require(cell==cells[row*3+column] && table_cell_address(grid,cell)==TableCellAddress{row,column},"Logical grid lookup did not roundtrip");
            }
            require(!table_cell_address(grid,body_story),"A foreign story acquired a cell address");
            for(auto outside:{TableCellAddress{3,0},TableCellAddress{0,3}}) {
                bool rejected=false;
                try { (void)table_cell_at(grid,outside.row,outside.column); } catch(const std::out_of_range&) { rejected=true; }
                require(rejected,"Out-of-grid lookup was accepted");
            }
            for(int fault=0;fault<4;++fault) {
                auto broken=grid;
                if(fault==0) broken.rows=0;
                if(fault==1) broken.columns=0;
                if(fault==2) broken.rows=std::numeric_limits<std::size_t>::max();
                if(fault==3) broken.cells.pop_back();
                bool rejected=false;
                try { (void)table_cell_at(broken,0,0); } catch(const std::invalid_argument&) { rejected=true; }
                require(rejected,"Invalid grid shape reached forward lookup"); rejected=false;
                try { (void)table_cell_address(broken,cells[0]); } catch(const std::invalid_argument&) { rejected=true; }
                require(rejected,"Invalid grid shape reached inverse lookup");
            }
            require(document->snapshot()==stable,"Cell address queries published state");
        }
        document->edit("Label cells",[&](Edit& edit) {
            for(std::size_t n=0;n<cells.size();++n) edit.insert({find_story(edit.state(),cells[n]).blocks.front().id,0},"C"+std::to_string(n));
        });
        const auto before=document->snapshot();
        editor.select_cells(id,cells[4],cells[0]);
        require(editor.table_selection()==TableCellRange{id,0,0,2,2,TableSelectionKind::cells},"Reverse cell rectangle was not normalized");
        require(editor.selected_text()=="C0\tC1\nC3\tC4" && document->snapshot()==before && !other.table_selection(),"Grid copy changed state or leaked to another view");
        editor.select_cells(id,cells[1],cells[4],TableSelectionKind::columns);
        require(editor.table_selection()->rows==3 && editor.selected_text()=="C1\nC4\nC7","Column selection did not expand");
        editor.select_cells(id,cells[3],cells[6],TableSelectionKind::rows);
        require(editor.table_selection()->columns==3,"Row selection did not expand");
        editor.remove_table_row();
        require(find_table(*document->snapshot(),id).rows==1,"Multi-row deletion did not remove the selection");
        document->undo();
        require(editor.table_selection()==TableCellRange{id,1,0,2,3,TableSelectionKind::rows},"Undo lost tracked grid endpoints");
        editor.select_cells(id,cells[0],cells[4]);
        CharacterFormatPatch bold; bold.bold=true; editor.format_characters(bold);
        require(editor.character_format().bold==true,"Grid character formatting did not aggregate");
        const auto outside=find_story(*document->snapshot(),cells[8]).blocks.front().id;
        require(!character_style_at(find_paragraph(*document->snapshot(),outside),0).bold,"Grid formatting leaked outside selection");
        document->undo();
        editor.erase_forward();
        require(find_table(*document->snapshot(),id).cells==cells && find_paragraph(*document->snapshot(),outside).text=="C8","Cell clear removed grid or outside text");
        for(auto n:{0,1,3,4}) require(find_paragraph(*document->snapshot(),find_story(*document->snapshot(),cells[n]).blocks.front().id).text.empty(),"Delete failed to clear all selected cells");
        document->undo(); editor.select_cells(id,cells[0],cells[4]); editor.insert("replacement\nsecond");
        require(find_table(*document->snapshot(),id).cells==cells && !editor.table_selection(),"Replacement changed topology or retained structural mode");
        require(find_story(*document->snapshot(),cells[0]).blocks.size()==2,"Grid replacement lost paragraph breaks");
        document->undo(); editor.select_cells(id,cells[0],cells[8],TableSelectionKind::table);
        editor.remove_table(); require(!editor.table_selection(),"Removed owner retained an active grid");
        document->undo(); require(editor.table_selection() && editor.table_selection()->rows==3,"Owner Undo failed to restore grid selection");
        editor.select_cells(id,cells[0],cells[0]);
        const auto parent=editor.selection().last.position.paragraph;
        editor.clear_table_selection(); editor.insert_table(1,1); editor.insert("nested");
        const auto nested_id=find_story(*document->snapshot(),paragraph_story(*document->snapshot(),editor.selection().last.position.paragraph)).owner;
        editor.select_cells(id,cells[0],cells[0]); editor.erase_backward();
        require(document->snapshot()->tables.size()==1 && find_story(*document->snapshot(),cells[0]).blocks.front().id==parent,"Cell clear left nested contents or lost its first paragraph");
        document->undo(); require(find_table(*document->snapshot(),nested_id).rows==1,"Clear Undo lost the nested table");
        const auto unchanged=document->snapshot(); bool rejected=false;
        try { editor.select_cells(id,cells[0],find_table(*unchanged,nested_id).cells[0]); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && document->snapshot()==unchanged,"Cross-owner selection was accepted");
        document->edit("Owned cell attachment",[&](Edit& edit) {
            const auto paragraph=find_story(edit.state(),cells[1]).blocks.front().id;
            const auto anchor=edit.add_bookmark("clear-image",{{{paragraph,0}},{{paragraph,0}}});
            const std::uint8_t pixel[]{255,0,0,255}; edit.add_image(anchor,{},1,1,pixel); edit.add_field(FieldKind::page,{{paragraph,0}});
        });
        const auto frozen=document->snapshot(); editor.select_cells(id,cells[1],cells[1]); editor.erase_forward();
        require(document->snapshot()->objects.empty() && document->snapshot()->fields.empty() && frozen->objects[0].image->pixels()[0]==255,"Clearing a cell left attachments/fields or mutated its retained resource");
        document->undo(); require(document->snapshot()->objects.size()==1 && document->snapshot()->fields.size()==1,"Clear Undo lost attached content");
        TableProperties properties; properties.alignment=TableAlignment::right; properties.left_indent=360; properties.title="Accessible table"; properties.description="A description\nwith two lines";
        document->edit("Properties",[&](Edit& edit) { edit.set_table_properties(id,properties); });
        require(find_table(*document->snapshot(),id).properties==properties,"Canonical table properties were not retained");
        require(!document->edit("Equal properties",[&](Edit& edit) { edit.set_table_properties(id,properties); }),"Equal properties created history");
        const auto valid=document->snapshot(); properties.left_indent=-1; rejected=false;
        try { document->edit("Invalid properties",[&](Edit& edit) { edit.set_table_properties(id,properties); }); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && document->snapshot()==valid,"Invalid table properties published state");
        std::cout<<"PASS structural grid selection, TSV, scoped clear/replace/format, multi-band removal and history\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
