// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <turjan/docx.h>
#include "../../src/checkpoint_codec.h"
#include <iostream>
#include <string_view>
using namespace turjan;
namespace {
void require(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
template<class Action> void rejects(Action action) {
    bool rejected=false;
    try {action();} catch(const std::invalid_argument&) {rejected=true;}
    require(rejected,"Malformed note operation was accepted");
}
ParagraphId first(const DocumentState& state,StoryId story) {
    return find_story(state,story).blocks.front().id;
}
}
// Qualify separate note ownership through the existing atomic text/structure
// pipeline. File/render admission remains deliberately outside this model slice.
int main() {
    try {
        auto document=std::make_shared<Document>();ObjectId endnote=0,footnote=0,table=0,cell_note=0;
        BookmarkId anchor=0;ParagraphId note_text=0;
        document->edit("Independent notes",[&](Edit& e) {
            e.insert({1,0},"Body text");
            anchor=e.add_bookmark("endnote",{{{1,2}},{{1,2}}});
            endnote=e.add_anchored_object(AnchoredKind::endnote,anchor);
            note_text=first(e.state(),find_object(e.state(),endnote).content);
            e.insert({note_text,0},"Separate endnote text");
            const auto foot=e.add_bookmark("footnote",{{{1,5}},{{1,5}}});
            footnote=e.add_anchored_object(AnchoredKind::footnote,foot);
            e.insert({first(e.state(),find_object(e.state(),footnote).content),0},"Footnote text");
            table=e.insert_table(body_story,1,1,1);
            const auto cell=first(e.state(),find_table(e.state(),table).cells.front());
            const auto at=e.add_bookmark("cell-note",{{{cell,0}},{{cell,0}}});
            cell_note=e.add_anchored_object(AnchoredKind::endnote,at);
            e.insert({first(e.state(),find_object(e.state(),cell_note).content),0},"Cell endnote");
        });
        const auto initial=document->snapshot();
        require(find_story(*initial,find_object(*initial,endnote).content).kind==StoryKind::endnote &&
            find_story(*initial,find_object(*initial,footnote).content).kind==StoryKind::footnote,"Note roles became interchangeable");
        auto selection=document->track({{{note_text,2}},{{note_text,8}}});
        document->edit("Shift reference",[](Edit& e) {e.insert({1,1},"xx");});
        const auto shifted=document->snapshot();
        require(shifted->bookmarks.front().range.first.position.byte_offset==4 &&
            find_paragraph(*shifted,note_text).text=="Separate endnote text","Body typing moved note content");
        document->undo();
        // Owned note paragraphs share the editor context; cross-story ranges still reject.
        TextEditor editor(document);
        editor.select({{{note_text,0}},{{note_text,8}}});
        require(editor.selected_text()=="Separate","Owned note selection lost source context");
        rejects([&] {editor.select({{{1,0}},{{note_text,8}}});});
        document->edit("Edit note text",[&](Edit& e) {e.erase(note_text,0,8);e.insert({note_text,0},"Edited");});
        require(find_paragraph(*document->snapshot(),1).text=="Body text" &&
            find_paragraph(*document->snapshot(),note_text).text=="Edited endnote text","Note editing changed body text");
        document->undo();
        document->edit("Remove endnote",[&](Edit& e) {e.remove_anchored_object(endnote);});
        require(document->snapshot()->objects.size()==2 && selection.value().first.position.paragraph==1,"Deleted note left orphaned content/range");
        require(document->undo() && selection.value().first.position.paragraph==note_text &&
            selection.value().last.position.byte_offset==8,"Undo did not restore note identity/range");
        document->edit("Remove table",[&](Edit& e) {e.remove_table(table);});
        require(document->snapshot()->objects.size()==2,"Table deletion leaked its endnote");document->undo();
        const auto checkpoint=document->checkpoint();const auto encoded=typelior::encode_checkpoint(checkpoint);
        Document restored(typelior::decode_checkpoint(encoded));
        require(typelior::encode_checkpoint(restored.checkpoint())==encoded &&
            find_object(*restored.snapshot(),endnote).kind==AnchoredKind::endnote &&
            find_paragraph(*restored.snapshot(),note_text).text=="Separate endnote text","Recovery lost note kind/content");
        auto downgraded=encoded;downgraded[8+std::string_view("TypeliorCheckpoint").size()]=26;
        rejects([&] {(void)typelior::decode_checkpoint(downgraded);});
        auto truncated=encoded;truncated.pop_back();rejects([&] {(void)typelior::decode_checkpoint(truncated);});
        auto bad=*initial;
        for(auto& story:bad.stories) if(story.id==find_object(bad,endnote).content) story.kind=StoryKind::footnote;
        rejects([&] {validate_structure(bad);});
        bad=*initial;bad.bookmarks.front().range={{{note_text,0}},{{note_text,0}}};
        rejects([&] {validate_structure(bad);});
        const auto before=document->snapshot();
        rejects([&] {document->edit("Float endnote",[&](Edit& e) {e.set_object_placement(endnote,anchor,{});});});
        require(document->snapshot()==before,"Rejected note placement published a revision");
        bool unsupported=false;
        try {(void)export_docx(document->snapshot());} catch(const DocxUnsupported& e) {
            for(const auto& issue:e.issues()) unsupported|=issue.code=="anchored-objects";
        }
        require(unsupported,"Unmapped notes became silently admitted DOCX");
        Document legacy;const auto legacy_bytes=typelior::encode_checkpoint(legacy.checkpoint());
        require(legacy_bytes[8+std::string_view("TypeliorCheckpoint").size()]==1,"Ordinary documents were forced to v27");
        legacy.edit("Legacy footnote",[](Edit& e) {
            const auto at=e.add_bookmark("legacy-note",{{{1,0}},{{1,0}}});
            e.add_anchored_object(AnchoredKind::footnote,at);
        });
        const auto footnote_bytes=typelior::encode_checkpoint(legacy.checkpoint());
        require(footnote_bytes[8+std::string_view("TypeliorCheckpoint").size()]==1 &&
            typelior::encode_checkpoint(typelior::decode_checkpoint(footnote_bytes))==footnote_bytes,
            "Legacy footnote checkpoint profile changed");
        validate_structure(*initial);
        std::cout<<"PASS endnotes: distinct ownership, editing, reference maps, deletion, Undo, recovery and conservative DOCX gate\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
