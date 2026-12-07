// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
}
// Owned mixed blocks exercise both API selection directions, scoped formatting,
// atomic structure replacement, late/multiple views and exact identity Undo.
int main() {
    try {
        auto document=std::make_shared<Document>(); ObjectId first=0,second=0; ParagraphId middle=0,last=0,a=0,b=0;
        document->edit("Mixed blocks",[&](Edit& edit) {
            edit.insert({1,0},"left"); first=edit.insert_table(body_story,1,1,1);
            a=find_story(edit.state(),find_table(edit.state(),first).cells.front()).blocks.front().id; edit.insert({a,0},"one");
            middle=edit.append_paragraph("between"); second=edit.insert_table(body_story,3,1,1);
            b=find_story(edit.state(),find_table(edit.state(),second).cells.front()).blocks.front().id; edit.insert({b,0},"two");
            last=edit.append_paragraph("right");
        });
        TextEditor editor(document),other(document); other.select({{{b,1}},{{b,1}}});
        const auto source=document->snapshot();
        editor.select({{{1,0}},{{last,0}}});
        require(editor.selected_paragraphs().size()==4,"Paragraph formatting included the unselected end paragraph");
        editor.select({{{1,2}},{{last,3}}});
        require(editor.block_selection() && editor.selected_text()=="ft\none\nbetween\ntwo\nrig","Mixed selection lost tables or boundary bytes");
        require(editor.selected_paragraphs().size()==5 && !other.block_selection() && document->snapshot()==source,"Selection changed content or another view");
        CharacterFormatPatch bold; bold.bold=true; editor.format_characters(bold);
        require(!character_style_at(find_paragraph(*document->snapshot(),1),0).bold && character_style_at(find_paragraph(*document->snapshot(),1),2).bold &&
                character_style_at(find_paragraph(*document->snapshot(),a),0).bold && !character_style_at(find_paragraph(*document->snapshot(),last),4).bold,"Mixed formatting escaped the selected boundary");
        document->undo(); editor.change_case(CaseChange::upper);
        require(find_paragraph(*document->snapshot(),1).text=="leFT" && find_paragraph(*document->snapshot(),last).text=="RIGht","Mixed case change lost outside text");
        document->undo(); editor.insert("Z");
        require(document->snapshot()->tables.empty() && document->snapshot()->paragraphs.size()==1 && document->snapshot()->paragraphs.front()->text=="leZht","Mixed replacement damaged outside prefix/suffix");
        document->undo();
        require(find_table(*document->snapshot(),first).cells==find_table(*source,first).cells && other.selection().last.position.paragraph==b && other.selection().last.position.byte_offset==1,"Undo lost table IDs or another view's caret");
        editor.select({{{last,3}},{{1,2}}}); require(editor.selected_text()=="ft\none\nbetween\ntwo\nrig","Reverse mixed selection changed order");
        editor.select({{{a,1}},{{b,1}}});
        require(editor.selected_text()=="one\nbetween\ntwo","Cross-table endpoints failed structural closure");
        editor.erase_forward();
        require(document->snapshot()->tables.empty() && find_paragraph(*document->snapshot(),1).text=="left" && find_paragraph(*document->snapshot(),last).text=="right","Deleting tables plus intervening paragraph changed outside content");
        document->undo(); editor.select({{{a,0}},{{a,3}}});
        require(!editor.block_selection() && editor.selected_text()=="one","Ordinary cell selection acquired document scope");
        // A table-only interval creates its replacement paragraph at that boundary.
        document->edit("Second cell",[&](Edit& edit) { edit.insert_table_column(first,1); });
        const auto cell2=find_story(*document->snapshot(),find_table(*document->snapshot(),first).cells.back()).blocks.front().id;
        editor.select({{{a,0}},{{cell2,0}}}); editor.insert("table replacement");
        const auto& blocks=find_story(*document->snapshot(),body_story).blocks;
        require(blocks.size()==5 && blocks[1].kind==BlockKind::paragraph && find_paragraph(*document->snapshot(),blocks[1].id).text=="table replacement" && document->snapshot()->tables.size()==1,"Table-only replacement was appended at the wrong boundary");
        document->undo(); editor.select_document();
        require(editor.block_selection() && editor.selected_paragraphs().size()==6,"Whole document missed a cell");
        const auto before=document->snapshot(); bool rejected=false;
        try { editor.insert("\xff"); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && document->snapshot()==before && editor.block_selection(),"Invalid UTF-8 changed the mixed selection/document");
        editor.erase_backward(); require(document->snapshot()->tables.empty() && document->snapshot()->paragraphs.size()==1 && document->snapshot()->paragraphs.front()->text.empty(),"Delete All left tables behind");
        document->undo();
        std::cout<<"PASS mixed tables/paragraphs, reverse and partial ranges, formatting, replacement, independent carets and Undo\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
