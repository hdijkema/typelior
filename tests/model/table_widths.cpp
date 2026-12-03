// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
#include <limits>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
}
// Widths are physical authored values independent of fonts, layout and widgets.
int main() {
    try {
        auto document=std::make_shared<Document>(); TextEditor editor(document);
        const auto id=editor.insert_table(2,3); editor.insert("unchanged");
        const auto original=document->snapshot(); const auto cells=find_table(*original,id).cells;
        const auto selection=editor.selection().last.position;
        document->edit("Width fixture",[&](Edit& edit) { edit.set_table_column_widths(id,{1440,2880,1440}); });
        require(find_table(*original,id).column_widths.empty(),"Width edit mutated a frozen snapshot");
        require(find_table(*document->snapshot(),id).cells==cells && editor.selection().last.position.byte_offset==selection.byte_offset,
            "Width edit changed cell identities or selection");
        require(!document->edit("Equal widths",[&](Edit& edit) { edit.set_table_column_widths(id,{1440,2880,1440}); }),"Equal widths created a revision");
        for(const auto widths : {std::vector<Twips>{1000},std::vector<Twips>{216,1000,1000},std::vector<Twips>{-1,1000,1000},
                std::vector<Twips>{std::numeric_limits<Twips>::max(),1000,1000}}) {
            const auto before=document->snapshot(); bool rejected=false;
            try { document->edit("Invalid widths",[&](Edit& edit) { edit.set_table_column_widths(id,widths); }); }
            catch(const std::invalid_argument&) { rejected=true; }
            require(rejected && document->snapshot()==before,"Invalid width command published state");
        }
        require(document->undo() && find_table(*document->snapshot(),id).column_widths.empty(),"Width Undo did not restore automatic columns");
        document->redo();
        Document imported(document->checkpoint());
        require(find_table(*imported.snapshot(),id).column_widths==std::vector<Twips>{1440,2880,1440},"Checkpoint import lost widths");
        document->edit("Insert column",[&](Edit& edit) { edit.insert_table_column(id,1); });
        require(find_table(*document->snapshot(),id).column_widths==std::vector<Twips>{1440,2880,2880,1440},"Inserted column did not inherit neighbor width");
        document->edit("Remove column",[&](Edit& edit) { edit.remove_table_column(id,2); });
        require(find_table(*document->snapshot(),id).column_widths==std::vector<Twips>{1440,2880,1440},"Column deletion damaged width membership");
        document->edit("Insert row",[&](Edit& edit) { edit.insert_table_row(id,1); });
        require(find_table(*document->snapshot(),id).column_widths==std::vector<Twips>{1440,2880,1440},"Row insertion changed column widths");
        document->edit("Automatic",[&](Edit& edit) { edit.set_table_column_widths(id,{}); });
        require(find_table(*document->snapshot(),id).column_widths.empty(),"Automatic columns did not clear authored widths");
        auto invalid=std::make_shared<DocumentState>(*document->snapshot()); invalid->tables.front().column_widths={500};
        bool rejected=false;
        try { Document bad({invalid,document->checkpoint().next_id}); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected,"Malformed imported widths were accepted");
        std::cout << "PASS physical table widths, no-op/validation, history and structural edits\n";
        return 0;
    } catch(const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
