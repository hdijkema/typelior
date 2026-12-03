// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <turjan/fields.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
ParagraphId first(const DocumentState& state, StoryId cell) { return find_story(state, cell).blocks.front().id; }
void caret(TextEditor& editor, ParagraphId paragraph, std::size_t offset=0) { editor.select({{{paragraph,offset}},{{paragraph,offset}}}); }

// Every edge/middle band must retain surviving identities and independently map
// multiple views to corresponding neighbors, then restore exact byte selections.
void bands(bool row, std::size_t index) {
    auto document=std::make_shared<Document>();
    TextEditor editor(document), other(document), surviving(document);
    const auto id=editor.insert_table(3,3);
    const auto original=find_table(*document->snapshot(),id);
    document->edit("Label cells",[&](Edit& edit) {
        for(std::size_t i=0;i<original.cells.size();++i)
            edit.insert({first(edit.state(),original.cells[i]),0},"cell-"+std::to_string(i));
    });
    const auto selected=(row ? index*3+1 : 3+index);
    const auto second=(row ? index*3+2 : 6+index);
    const auto neighbor=index<2 ? index+1 : index-1;
    const auto target=(row ? neighbor*3+1 : 3+neighbor);
    const auto other_target=(row ? neighbor*3+2 : 6+neighbor);
    caret(editor,first(*document->snapshot(),original.cells[selected]),2);
    caret(other,first(*document->snapshot(),original.cells[second]),4);
    caret(surviving,first(*document->snapshot(),original.cells[target]),3);
    const auto before=document->snapshot();
    bool invalid=false;
    try { document->edit("Invalid band",[&](Edit& edit) {
        if(row) edit.remove_table_row(id,3); else edit.remove_table_column(id,3);
    }); } catch(const std::out_of_range&) { invalid=true; }
    require(invalid && document->snapshot()==before,"Invalid band published changes");
    if(row) editor.remove_table_row(); else editor.remove_table_column();
    const auto after=document->snapshot(); validate_structure(*after);
    const auto reduced=find_table(*after,id);
    std::vector<StoryId> expected;
    for(std::size_t r=0;r<3;++r) for(std::size_t c=0;c<3;++c)
        if((row ? r : c)!=index) expected.push_back(original.cells[r*3+c]);
    require(reduced.rows==(row ? 2u : 3u) && reduced.columns==(row ? 3u : 2u) && reduced.cells==expected,
        "Deletion changed surviving cell identities/order");
    require(editor.selection().last.position.paragraph==first(*after,original.cells[target]) && editor.selection().last.position.byte_offset==0 &&
        other.selection().last.position.paragraph==first(*after,original.cells[other_target]) && other.selection().last.position.byte_offset==0,
        "Deleted selections did not map to corresponding surviving neighbors");
    require(surviving.selection().last.position.byte_offset==3,"Deletion moved an unrelated selection");
    for(std::size_t i=0;i<original.cells.size();++i) {
        const bool removed=(row ? i/3 : i%3)==index;
        const auto found=std::find_if(after->stories.begin(),after->stories.end(),[&](const auto& s) { return s.id==original.cells[i]; });
        require((found==after->stories.end())==removed,"Deleted cell ownership leaked or a surviving story disappeared");
        if(!removed) require(find_paragraph(*after,first(*after,original.cells[i])).text=="cell-"+std::to_string(i),"Surviving cell text changed");
    }
    Document imported(document->checkpoint()); validate_structure(*imported.snapshot());
    require(find_table(*imported.snapshot(),id).cells==expected,"Reduced table checkpoint lost topology");
    require(document->undo() && find_table(*document->snapshot(),id).cells==original.cells &&
        editor.selection().last.position.byte_offset==2 && other.selection().last.position.byte_offset==4 &&
        other.selection().last.position.paragraph==first(*before,original.cells[second]),"Band Undo lost exact selections/topology");
    require(document->redo() && find_table(*document->snapshot(),id).cells==expected,"Band Redo changed surviving identities");
    document->undo();
    const auto atomic=document->snapshot();
    bool rejected=false;
    try { document->edit("Rollback reduced table",[&](Edit& edit) {
        edit.remove_table_row(id,0); edit.remove_table_column(id,99);
    }); } catch(const std::out_of_range&) { rejected=true; }
    require(rejected && document->snapshot()==atomic,"Failed compound removal published a partial graph");
}

// Removed roots own nested tables, image resources, fields and linked frame
// stories. External references become unresolved; frozen snapshots stay readable.
void nested() {
    auto document=std::make_shared<Document>(); TextEditor editor(document), child_view(document);
    const auto outer=editor.insert_table(2,2);
    const auto cells=find_table(*document->snapshot(),outer).cells;
    const auto parent=first(*document->snapshot(),cells[0]);
    const auto inner=editor.insert_table(1,2);
    editor.insert("nested");
    const auto inside=editor.selection().last.position.paragraph;
    caret(child_view,inside,3);
    FieldId external=0;
    document->edit("Owned attachments",[&](Edit& edit) {
        const auto target=edit.add_bookmark("target",{{{inside,0}},{{inside,6}}});
        external=edit.add_field(FieldKind::bookmark_text,{{1,0}},target);
        const auto anchor=edit.add_bookmark("anchor",{{{inside,0}},{{inside,0}}});
        const auto box=edit.add_anchored_object(AnchoredKind::text_box,anchor);
        edit.link_text_box(box,anchor,{});
        const std::uint8_t pixel[]{255,0,0,255};
        edit.add_image(anchor,{},1,1,pixel);
        edit.add_field(FieldKind::page,{{inside,1}});
    });
    caret(editor,parent);
    const auto frozen=document->snapshot();
    editor.remove_table_row(); validate_structure(*document->snapshot());
    const auto state=document->snapshot();
    require(state->tables.size()==1 && find_table(*state,outer).cells==std::vector<StoryId>{cells[2],cells[3]} &&
        state->objects.empty() && state->bookmarks.empty() && state->fields.size()==1,
        "Deleted band left nested ownership/attachments behind");
    require(child_view.selection().last.position.paragraph==first(*state,cells[2]),"Nested caret did not map into the same surviving column");
    require(evaluate_field(*state,external).text!= "nested","External REF still resolved a deleted bookmark");
    require(find_table(*frozen,inner).columns==2 && frozen->objects.back().image->pixels()[0]==255,"Deletion mutated a retained snapshot/resource");
    document->undo(); validate_structure(*document->snapshot());
    require(document->snapshot()->objects.size()==3 && child_view.selection().last.position.paragraph==inside &&
        child_view.selection().last.position.byte_offset==3 && evaluate_field(*document->snapshot(),external).text=="nested",
        "Nested band Undo lost attachments, references or exact caret");
    caret(editor,inside); editor.remove_table_row();
    require(document->snapshot()->tables.size()==1 && find_table(*document->snapshot(),outer).cells==cells &&
        paragraph_story(*document->snapshot(),editor.selection().last.position.paragraph)==cells[0],
        "Last inner row removal damaged the parent table");
}
}
int main() {
    try {
        for(bool row : {true,false}) for(std::size_t index=0;index<3;++index) bands(row,index);
        nested();
        for(bool row : {true,false}) {
            auto document=std::make_shared<Document>(); TextEditor editor(document);
            editor.insert_table(row ? 1 : 2,row ? 2 : 1);
            if(row) editor.remove_table_row(); else editor.remove_table_column();
            require(document->snapshot()->tables.empty() && paragraph_story(*document->snapshot(),editor.selection().last.position.paragraph)==body_story,
                "Last-band deletion did not remove the table/exit to its parent");
            require(document->undo() && document->snapshot()->tables.size()==1,"Last-band Undo lost the table");
            caret(editor,1); const auto unchanged=document->snapshot(); bool rejected=false;
            try { editor.remove_table_row(); } catch(const std::invalid_argument&) { rejected=true; }
            require(rejected && document->snapshot()==unchanged,"Body row removal changed state");
        }
        std::cout << "PASS table band deletion, neighbors, nested ownership, multi-view history and rollback\n";
        return 0;
    } catch(const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
