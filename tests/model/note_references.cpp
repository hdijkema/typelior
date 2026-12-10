// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <turjan/docx.h>
#include "../../src/checkpoint_codec.h"
#include <algorithm>
#include <atomic>
#include <iostream>
#include <thread>
using namespace turjan;
namespace {
const std::string slot(note_reference_character);
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<class Action> void rejects(Action action) {
    bool caught=false;try {action();} catch(const std::invalid_argument&) {caught=true;}
    require(caught,"Invalid note reference was accepted");
}
const Bookmark& anchor(const DocumentState& state,ObjectId note) {
    const auto id=find_object(state,note).anchor;
    for(const auto& b:state.bookmarks) if(b.id==id) return b;
    throw std::runtime_error("Missing note anchor");
}
ParagraphId content(const DocumentState& state,ObjectId note) {
    return find_story(state,find_object(state,note).content).blocks.front().id;
}

// Real source positions drive existing TextEditor motion and replacement. A
// second editor and note-content range must follow deletion/Undo without copies.
void navigation_deletion_and_history() {
    auto d=std::make_shared<Document>();ObjectId note=0;
    d->edit("Inline endnote",[&](Edit& e) {
        e.insert({1,0},"A\xc3\xa9Z");note=e.insert_note({1,1},AnchoredKind::endnote);
        e.insert({content(e.state(),note),0},"Owned note content");
    });
    require(find_paragraph(*d->snapshot(),1).text=="A"+slot+"\xc3\xa9Z","Reference has no source atom");
    require(editing_boundaries(*d->snapshot(),1)==std::vector<std::size_t>{0,1,4,6,7},"Reference caret sides are missing");
    const auto frozen=d->snapshot();const auto text=content(*frozen,note);
    auto inside=d->track({{{text,1}},{{text,5}}});
    TextEditor first(d),second(d);second.select({{{1,7}},{{1,7}}});
    first.select({{{1,1}},{{1,1}}});first.move_horizontal(1,true);
    require(first.selection().last.position.byte_offset==4 && first.selected_text()==slot,"Shift+Right did not select one source atom");
    first.move_horizontal(1,false);first.move_horizontal(-1,false);
    require(first.selection().last.position.byte_offset==1,"Left did not cross the complete reference");
    first.move_horizontal(1,false);first.erase_backward();
    require(d->snapshot()->objects.empty() && d->snapshot()->stories.size()==1 && d->snapshot()->bookmarks.empty() &&
        find_paragraph(*d->snapshot(),1).text=="A\xc3\xa9Z","Backspace left a note, anchor or placeholder");
    require(second.selection().last.position.byte_offset==4 && inside.value().first.position.paragraph==1,"Deletion left a stale selection");
    require(d->undo() && first.selection().last.position.byte_offset==4 && second.selection().last.position.byte_offset==7 &&
        inside.value().first.position.paragraph==text && inside.value().last.position.byte_offset==5,"Undo lost reference/content/caret identities");
    first.select({{{1,1}},{{1,1}}});first.erase_forward();
    require(d->snapshot()->objects.empty() && find_paragraph(*d->snapshot(),1).text=="A\xc3\xa9Z","Delete did not remove the note atomically");d->undo();
    first.select({{{1,0}},{{1,6}}});first.insert("Q");
    require(find_paragraph(*d->snapshot(),1).text=="QZ" && d->snapshot()->objects.empty(),"Selection replacement leaked a note");d->undo();
    d->edit("Explicit note removal",[&](Edit& e) {e.remove_anchored_object(note);});
    require(find_paragraph(*d->snapshot(),1).text=="A\xc3\xa9Z" && d->snapshot()->bookmarks.empty(),"Explicit removal left its source slot");d->undo();
    require(find_object(*frozen,note).inline_reference && find_paragraph(*frozen,text).text=="Owned note content","Editing mutated a retained snapshot");
    // Plain UTF-8 copy retains the object character, not its owned story. A plain
    // paste is literal text and must never manufacture a second managed note.
    first.select({{{1,1}},{{1,4}}});const auto copied=first.selected_text();
    first.select({{{1,7}},{{1,7}}});first.insert(copied);
    require(d->snapshot()->objects.size()==1 && find_paragraph(*d->snapshot(),1).text=="A"+slot+"\xc3\xa9Z"+slot,"Plain paste cloned note ownership");
    first.erase_backward();require(d->snapshot()->objects.size()==1,"Erasing a literal object character deleted the real note");d->undo();d->undo();
}

// Atomic objects segment adjacent Unicode independently; the core Unicode API
// and literal object characters retain their untailored grapheme behavior.
void unicode_and_transform_maps() {
    auto d=std::make_shared<Document>();ObjectId note=0;
    d->edit("Combining neighbors",[&](Edit& e) {e.insert({1,0},"\xd8\x80\xcc\x81Z");note=e.insert_note({1,2},AnchoredKind::footnote);});
    require(editing_boundaries(*d->snapshot(),1)==std::vector<std::size_t>{0,2,5,7,8},"Combining/prepend text consumed a reference side");
    const auto raw=find_paragraph(*d->snapshot(),1).text;
    require(grapheme_boundaries(raw)!=editing_boundaries(*d->snapshot(),1),"Unicode conformance and document tailoring became conflated");
    TextEditor editor(d);editor.select({{{1,5}},{{1,5}}});editor.erase_forward();
    require(d->snapshot()->objects.size()==1 && find_paragraph(*d->snapshot(),1).text=="\xd8\x80"+slot+"Z","Delete consumed a reference with its adjacent mark");d->undo();
    editor.select({{{1,5}},{{1,5}}});editor.erase_backward();
    require(d->snapshot()->objects.empty() && find_paragraph(*d->snapshot(),1).text=="\xd8\x80\xcc\x81Z","Backspace deleted neighboring marks");d->undo();
    d->edit("Split before reference",[&](Edit& e) {
        const auto next=e.split_paragraph({1,2});
        require(anchor(e.state(),note).range.first.position.paragraph==next && anchor(e.state(),note).range.first.position.byte_offset==0,"Split did not move the reference");
        e.join_paragraphs(1,next);
    });
    require(anchor(*d->snapshot(),note).range.first.position.byte_offset==2,"Join did not restore reference offset");
    d->edit("Split after reference",[&](Edit& e) {
        const auto next=e.split_paragraph({1,5});
        require(anchor(e.state(),note).range.first.position.paragraph==1,"Right-side split moved the reference away from its slot");
        e.join_paragraphs(1,next);
    });
    Document casing;ObjectId c=0;
    casing.edit("Case map",[&](Edit& e) {
        e.insert({1,0},"\xc4\xb1z");c=e.insert_note({1,2},AnchoredKind::endnote);e.change_case(1,0,6,CaseChange::upper);
    });
    require(find_paragraph(*casing.snapshot(),1).text=="I"+slot+"Z" && anchor(*casing.snapshot(),c).range.first.position.byte_offset==1,"Case byte map detached the reference");
    casing.edit("Typing before reference",[](Edit& e) {e.insert({1,1},"before");});
    require(anchor(*casing.snapshot(),c).range.first.position.byte_offset==7,"Left-side typing did not move the reference");
    casing.edit("Typing after reference",[](Edit& e) {e.insert({1,10},"after");});
    require(anchor(*casing.snapshot(),c).range.first.position.byte_offset==7,"Right-side typing moved the reference");
}

// Body and nested-cell references must use the same deletion closure as mixed
// Ctrl+A and rectangular cell clearing, with exact owned content restored by Undo.
void adjacent_and_structural_selection() {
    auto d=std::make_shared<Document>();ObjectId a=0,b=0,table=0;
    d->edit("Adjacent references",[&](Edit& e) {
        e.insert({1,0},"AB");a=e.insert_note({1,1},AnchoredKind::endnote);b=e.insert_note({1,1},AnchoredKind::footnote);
    });
    require(anchor(*d->snapshot(),a).range.first.position.byte_offset==4 && anchor(*d->snapshot(),b).range.first.position.byte_offset==1,"Adjacent insertion reused a slot");
    d->edit("Erase both",[](Edit& e) {e.erase(1,1,7);});
    require(d->snapshot()->objects.empty() && d->snapshot()->bookmarks.empty() && find_paragraph(*d->snapshot(),1).text=="AB","Range deletion skipped an adjacent reference");d->undo();
    d->edit("Nested cell notes",[&](Edit& e) {
        table=e.insert_table(body_story,1,1,1);
        const auto cell=find_table(e.state(),table).cells.front();
        const auto p=find_story(e.state(),cell).blocks.front().id;
        e.insert({p,0},"Cell");e.insert_note({p,2},AnchoredKind::endnote);
        const auto nested=e.insert_table(cell,1,1,1);
        const auto inner=find_story(e.state(),find_table(e.state(),nested).cells.front()).blocks.front().id;
        e.insert_note({inner,0},AnchoredKind::footnote);
        const auto after=e.append_paragraph("Tail");e.insert_note({after,2},AnchoredKind::endnote);
    });
    const auto original=d->snapshot();TextEditor editor(d);editor.select_document();editor.insert("");
    require(d->snapshot()->objects.empty() && d->snapshot()->tables.empty() && d->snapshot()->stories.size()==1 &&
        d->snapshot()->bookmarks.empty() && find_paragraph(*d->snapshot(),1).text.empty(),"Mixed Ctrl+A left note ownership or shifted endpoints");
    d->undo();require(d->snapshot()->objects.size()==5 && d->snapshot()->tables.size()==2,"Mixed selection Undo lost notes");
    const auto cell=find_table(*d->snapshot(),table).cells.front();
    editor.select_cells(table,cell,cell);editor.insert("");
    require(d->snapshot()->objects.size()==3 && d->snapshot()->tables.size()==1,"Cell clearing affected outside notes or retained nested notes");
    d->undo();require(d->snapshot()->objects.size()==original->objects.size(),"Cell clearing Undo lost note identities");
}

// Recovery carries ownership explicitly. A placeholder alone is not a note;
// malformed roles/slots/anchors and downgraded payloads reject before publication.
void recovery_and_validation() {
    Document d;ObjectId note=0;
    d.edit("Recovery note",[&](Edit& e) {e.insert({1,0},"AB");note=e.insert_note({1,1},AnchoredKind::endnote);e.insert({content(e.state(),note),0},"Persisted body");});
    const auto bytes=typelior::encode_checkpoint(d.checkpoint());
    const auto version=8+std::string_view("TypeliorCheckpoint").size();
    require(bytes[version]==28,"Managed reference did not select v28");
    Document restored(typelior::decode_checkpoint(bytes));
    require(typelior::encode_checkpoint(restored.checkpoint())==bytes && find_object(*restored.snapshot(),note).inline_reference,"Recovery lost inline ownership");
    auto bad=bytes;bad[version]=27;rejects([&] {(void)typelior::decode_checkpoint(bad);});
    bad=bytes;bad.pop_back();rejects([&] {(void)typelior::decode_checkpoint(bad);});
    bad=bytes;for(auto i=bad.size()-8;i<bad.size();++i) bad[i]=0;rejects([&] {(void)typelior::decode_checkpoint(bad);});
    auto state=*d.snapshot();state.bookmarks.front().range.first.affinity=Affinity::before;state.bookmarks.front().range.last.affinity=Affinity::before;
    rejects([&] {validate_structure(state);});
    state=*d.snapshot();auto changed=std::make_shared<Paragraph>(*state.paragraphs.front());changed->text="AxxxB";state.paragraphs.front()=changed;
    rejects([&] {validate_structure(state);});
    const auto before=d.snapshot();rejects([&] {d.edit("Wrong object kind",[](Edit& e) {e.insert_note({1,0},AnchoredKind::image);});});
    require(d.snapshot()==before,"Invalid reference insertion published text");
    rejects([&] {d.edit("Split UTF-8 slot",[](Edit& e) {e.erase(1,2,4);});});
    require(d.snapshot()==before,"Partial slot erase published state");
    ObjectId aborted=0;
    try {d.edit("Aborted reference",[&](Edit& e) {aborted=e.insert_note({1,0},AnchoredKind::footnote);throw std::runtime_error("abort");});}
    catch(const std::runtime_error&) {}
    require(d.snapshot()==before,"Aborted insertion leaked a placeholder/story");
    d.edit("After abort",[&](Edit& e) {require(e.insert_note({1,0},AnchoredKind::footnote)>aborted,"Aborted note identity was reused");});
    state=*d.snapshot();state.objects.back().anchor=state.objects.front().anchor;
    rejects([&] {validate_structure(state);});
    bad=typelior::encode_checkpoint(d.checkpoint());
    std::copy_n(bad.end()-16,8,bad.end()-8);rejects([&] {(void)typelior::decode_checkpoint(bad);});
    Document literal;literal.edit("Literal object character",[](Edit& e) {e.insert({1,0},slot+"\xcc\x81");});
    const auto literal_bytes=typelior::encode_checkpoint(literal.checkpoint());
    require(literal_bytes[version]==1 && editing_boundaries(*literal.snapshot(),1)==grapheme_boundaries(slot+"\xcc\x81") &&
        typelior::decode_checkpoint(literal_bytes).state->objects.empty(),"Literal object text became a managed reference");
    Document collision;ObjectId collision_note=0;
    collision.edit("Caller bookmark",[&](Edit& e) {
        e.add_bookmark("_TurjanNote3",{{{1,0}},{{1,0}}});collision_note=e.insert_note({1,0},AnchoredKind::footnote);
    });
    collision.edit("Remove only owned anchor",[&](Edit& e) {e.remove_anchored_object(collision_note);});
    require(collision.snapshot()->bookmarks.size()==1 && collision.snapshot()->bookmarks.front().name=="_TurjanNote3","Internal anchor collision removed a caller bookmark");
    Document reopened(import_docx(export_docx(d.snapshot()).bytes).checkpoint);
    require(reopened.snapshot()->objects.size()==2,"DOCX lost owned source references");
    bool retained=false;
    for(const auto& object:reopened.snapshot()->objects) {
        require(object.inline_reference,"DOCX restored a legacy attachment instead of an atom");
        retained |= find_paragraph(*reopened.snapshot(),content(*reopened.snapshot(),object.id)).text=="Persisted body";
    }
    require(retained,"DOCX lost the owned note body");
    Document literal_reopened(import_docx(export_docx(literal.snapshot()).bytes).checkpoint);
    require(literal_reopened.snapshot()->objects.empty() && find_paragraph(*literal_reopened.snapshot(),1).text==slot+"\xcc\x81","DOCX invented ownership for literal object text");
}

// Workers see immutable complete states while the owner removes/restores notes.
// This is an ownership/race contract, not a document-size performance benchmark.
void immutable_readers() {
    Document d;d.edit("Reader note",[](Edit& e) {e.insert_note({1,0},AnchoredKind::endnote);});
    std::atomic<bool> stop=false,valid=true,started=false;
    std::thread reader([&] {
        try {while(!stop) {const auto s=d.snapshot();validate_structure(*s);(void)editing_boundaries(*s,1);started=true;}}
        catch(...) {valid=false;started=true;}
    });
    while(!started) std::this_thread::yield();
    try {for(int i=0;i<30;++i) {const auto note=d.snapshot()->objects.front().id;d.edit("Remove reference",[&](Edit& e) {e.remove_anchored_object(note);});d.undo();}}
    catch(...) {stop=true;reader.join();throw;}
    stop=true;reader.join();require(valid,"Reader observed an incomplete reference/ownership state");
}
}
int main() {
    try {
        navigation_deletion_and_history();unicode_and_transform_maps();adjacent_and_structural_selection();recovery_and_validation();immutable_readers();
        std::cout<<"PASS atomic note references: caret sides, selection, deletion, closure/Undo, Unicode, recovery and immutable readers\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
