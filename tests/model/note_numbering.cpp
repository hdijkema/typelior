// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/notes.h>
#include <turjan/text_editor.h>
#include <turjan/docx.h>
#include "../../src/checkpoint_codec.h"
#include <iostream>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<class Action> void rejects(Action f) {bool caught=false;try {f();} catch(const std::invalid_argument&) {caught=true;}require(caught,"Invalid note policy/context accepted");}
const NoteLabel& find(const std::vector<NoteLabel>& labels,ObjectId id) {
    for(const auto& n:labels) if(n.note==id) return n;
    throw std::runtime_error("Missing derived note label");
}
// Numbering follows reference order, not allocation, and keeps independent kinds
// across ordinary/nested cell text. Formatting and numbers never become source text.
void order_styles_and_history() {
    auto d=std::make_shared<Document>();ObjectId late=0,early=0,foot=0,cell_note=0;
    d->edit("References",[&](Edit& e) {
        e.insert({1,0},"Body text");late=e.insert_note({1,8},AnchoredKind::endnote);early=e.insert_note({1,0},AnchoredKind::endnote);
        foot=e.insert_note({1,5},AnchoredKind::footnote);
        const auto table=e.insert_table(body_story,1,1,1);
        const auto cell=find_story(e.state(),find_table(e.state(),table).cells.front()).blocks.front().id;
        cell_note=e.insert_note({cell,0},AnchoredKind::endnote);
    });
    const auto source=d->snapshot();auto labels=note_labels(*source);
    require(labels.size()==4 && labels[0].note==early && find(labels,early).text=="i" && find(labels,late).text=="ii" &&
        find(labels,foot).text=="1" && find(labels,cell_note).text=="iii","Reference order/default independent counters are wrong");
    for(const auto& n:labels) require(n.reference_style.script==ScriptPosition::superscript,"New reference is not superscript");
    const auto text=find_paragraph(*source,1).text;
    auto settings=source->notes;settings.endnotes.format=NoteNumberFormat::upper_roman;settings.endnotes.start=9;
    d->edit("Numbering policy",[&](Edit& e) {e.set_note_settings(settings);});
    labels=note_labels(*d->snapshot());require(find(labels,early).text=="IX" && find(labels,cell_note).text=="XI" && find_paragraph(*d->snapshot(),1).text==text,"Policy rewrote source or failed Roman projection");
    require(!d->edit("Identical policy",[&](Edit& e) {e.set_note_settings(settings);}),"Identical note policy created history");
    d->edit("Remove first",[&](Edit& e) {e.remove_anchored_object(early);});
    require(find(note_labels(*d->snapshot()),late).text=="IX","Deleting first reference did not renumber");d->undo();
    require(find(note_labels(*d->snapshot()),late).text=="X","Undo did not restore numbering");
    const auto n=find(note_labels(*d->snapshot()),late);
    d->edit("Reference appearance",[&](Edit& e) {CharacterFormatPatch p;p.bold=true;p.color=0x336699;e.format_characters(n.at.paragraph,n.at.byte_offset,n.at.byte_offset+3,p);});
    const auto styled=find(note_labels(*d->snapshot()),late);
    require(styled.text=="X" && styled.reference_style.bold && styled.reference_style.color==0x336699,"Reference formatting/number identity diverged");
    require(find(note_labels(*source),late).text=="ii","Derived labels mutated retained state");
}
// Default marker appearance is isolated from ordinary typing before/after it,
// including adjacent markers and explicit user-selected typing attributes.
void typing_appearance() {
    auto d=std::make_shared<Document>();ObjectId note=0;
    d->edit("Only reference",[&](Edit& e) {note=e.insert_note({1,0},AnchoredKind::endnote);});
    TextEditor editor(d);
    for(auto at:{0u,3u}) {
        editor.select({{{1,at}},{{1,at}}});require(editor.character_format().script==ScriptPosition::normal,"Reference appearance leaked into caret typing");
        editor.insert("x");require(character_style_at(find_paragraph(*d->snapshot(),1),at).script==ScriptPosition::normal,"Typed text inherited note superscript");d->undo();
    }
    editor.select({{{1,0}},{{1,3}}});require(editor.character_format().script==ScriptPosition::superscript,"Selected note lost its authored appearance");
    editor.insert("replacement");require(find_paragraph(*d->snapshot(),1).style.character.script==ScriptPosition::normal && character_style_at(find_paragraph(*d->snapshot(),1),0).script==ScriptPosition::normal,"Replacing note leaked marker formatting");d->undo();
    d->edit("Adjacent reference",[](Edit& e) {e.insert_note({1,3},AnchoredKind::footnote);});
    editor.select({{{1,6}},{{1,6}}});require(editor.character_format().script==ScriptPosition::normal,"Adjacent markers leaked typing style");
    CharacterFormatPatch super;super.script=ScriptPosition::superscript;editor.format_characters(super);editor.insert("Y");
    require(character_style_at(find_paragraph(*d->snapshot(),1),6).script==ScriptPosition::superscript,"Explicit typing style was ignored");
    auto mixed=std::make_shared<Document>();
    mixed->edit("Reference before table",[](Edit& e) {e.insert_note({1,0},AnchoredKind::endnote);e.insert_table(body_story,1,1,1);});
    TextEditor all(mixed);all.select_document();all.insert("ordinary");
    const auto replaced=mixed->snapshot();
    require(replaced->objects.empty() && replaced->tables.empty() && find_paragraph(*replaced,1).text=="ordinary" &&
        character_style_at(find_paragraph(*replaced,1),0).script==ScriptPosition::normal,"Mixed Ctrl+A replacement inherited note appearance");
}
// Page-based counters require a complete, current context; no partially known
// occurrence may silently assign an incorrect resolved number to a later note.
void page_policy_and_validation() {
    Document d;ObjectId a=0,b=0,c=0;
    d.edit("Page notes",[&](Edit& e) {
        e.insert({1,0},"ABC");a=e.insert_note({1,0},AnchoredKind::footnote);b=e.insert_note({1,4},AnchoredKind::footnote);c=e.insert_note({1,8},AnchoredKind::footnote);
        auto s=e.state().notes;s.footnotes.start=7;s.footnotes.restart=NoteRestart::each_page;e.set_note_settings(s);
    });
    for(const auto& n:note_labels(*d.snapshot())) require(n.status==NoteLabelStatus::needs_layout && n.text.empty(),"Page restart invented a label without layout");
    NoteLayout layout{d.snapshot()->revision,3,{{a,1},{b,1},{c,3}}};auto labels=note_labels(*d.snapshot(),&layout);
    require(find(labels,a).text=="7" && find(labels,b).text=="8" && find(labels,c).text=="7","Per-page restart is wrong");
    auto partial=layout;partial.occurrences.erase(partial.occurrences.begin());
    for(const auto& n:note_labels(*d.snapshot(),&partial)) require(n.status==NoteLabelStatus::needs_layout,"Partial context resolved speculative numbering");
    auto bad=layout;bad.occurrences.push_back({a,2});rejects([&] {note_labels(*d.snapshot(),&bad);});
    bad=layout;bad.occurrences.front().page=0;rejects([&] {note_labels(*d.snapshot(),&bad);});
    bad=layout;bad.occurrences.front().note=99999;rejects([&] {note_labels(*d.snapshot(),&bad);});
    auto invalid=d.snapshot()->notes;invalid.endnotes.start=0;const auto before=d.snapshot();rejects([&] {d.edit("Bad policy",[&](Edit& e) {e.set_note_settings(invalid);});});
    require(d.snapshot()==before,"Invalid policy published state");
    d.edit("Change source",[](Edit& e) {e.insert({1,0},"x");});bool stale=false;try {note_labels(*d.snapshot(),&layout);} catch(const RevisionConflict&) {stale=true;}require(stale,"Stale note layout was accepted");
    Document secondary;
    secondary.edit("Secondary flow",[](Edit& e) {
        const auto at=e.add_bookmark("frame",{{{1,0}},{{1,0}}});const auto box=e.add_anchored_object(AnchoredKind::text_box,at);
        const auto table=e.insert_table(find_object(e.state(),box).content,1,1,1);
        const auto p=find_story(e.state(),find_table(e.state(),table).cells.front()).blocks.front().id;e.insert_note({p,0},AnchoredKind::endnote);
    });
    const auto outside=note_labels(*secondary.snapshot());require(outside.size()==1 && outside.front().status==NoteLabelStatus::unsupported_story && outside.front().text.empty(),"Secondary note silently entered body numbering");
}
// Persist policy and reference appearance without changing earlier default byte
// profiles; ordinary DOCX settings roundtrip while actual notes stay gated.
void recovery_and_docx() {
    Document d;d.edit("Note policy",[](Edit& e) {
        auto s=e.state().notes;s.footnotes.start=65535;s.footnotes.restart=NoteRestart::each_section;
        s.endnotes.format=NoteNumberFormat::upper_roman;s.endnotes.start=49;s.footnote_placement=FootnotePlacement::beneath_text;s.endnote_placement=EndnotePlacement::document_end;e.set_note_settings(s);
    });
    auto bytes=typelior::encode_checkpoint(d.checkpoint());require(bytes[8+std::string_view("TypeliorCheckpoint").size()]==29,"Nondefault note policy did not select v29");
    Document restored(typelior::decode_checkpoint(bytes));require(restored.snapshot()->notes==d.snapshot()->notes && typelior::encode_checkpoint(restored.checkpoint())==bytes,"Recovery lost note policy");
    auto invalid=bytes;invalid[invalid.size()-64]=3;rejects([&] {typelior::decode_checkpoint(invalid);});
    invalid=bytes;for(auto i=invalid.size()-56;i<invalid.size()-48;++i) invalid[i]=0;rejects([&] {typelior::decode_checkpoint(invalid);});
    const auto output=export_docx(d.snapshot());Document reopened(import_docx(output.bytes).checkpoint);require(reopened.snapshot()->notes==d.snapshot()->notes,"DOCX lost effective note settings");
    bytes.pop_back();rejects([&] {typelior::decode_checkpoint(bytes);});
    Document ordinary;require(typelior::encode_checkpoint(ordinary.checkpoint())[8+std::string_view("TypeliorCheckpoint").size()]==1,"Ordinary checkpoint changed version");
    d.edit("Actual note",[](Edit& e) {e.insert_note({1,0},AnchoredKind::endnote);});
    const auto combined=typelior::encode_checkpoint(d.checkpoint());Document recovered(typelior::decode_checkpoint(combined));
    const auto labels=note_labels(*recovered.snapshot());require(labels.size()==1 && labels.front().text=="XLIX" && labels.front().reference_style.script==ScriptPosition::superscript && typelior::encode_checkpoint(recovered.checkpoint())==combined,"Combined policy/reference/style recovery changed");
    Document notes_reopened(import_docx(export_docx(d.snapshot()).bytes).checkpoint);
    require(note_labels(*notes_reopened.snapshot()).size()==1,"DOCX lost actual note");
    const auto note=d.snapshot()->objects.front().id;
    NoteMarker marker;marker.style.family="Times New Roman";marker.style.size=180;marker.style.script=ScriptPosition::superscript;
    marker.style.color=0x663399;marker.style.tracking=12;marker.style.ligatures=LigatureMode::none;
    d.edit("Marker appearance",[&](Edit& e) {e.set_note_marker(note,marker);});
    const auto marked=d.checkpoint();const auto encoded=typelior::encode_checkpoint(marked);
    require(encoded[8+std::string_view("TypeliorCheckpoint").size()]==30,"Marker did not select v30");
    Document decoded(typelior::decode_checkpoint(encoded));
    require(find_object(*decoded.snapshot(),note).note_marker==marker && typelior::encode_checkpoint(decoded.checkpoint())==encoded,"Marker recovery changed appearance");
    const auto before=d.snapshot();d.edit("Same marker",[&](Edit& e) {e.set_note_marker(note,marker);});require(d.snapshot()==before,"Marker no-op published a revision");
    d.undo();require(!find_object(*d.snapshot(),note).note_marker,"Marker Undo lost default appearance");d.redo();
    Document marker_reopened(import_docx(export_docx(d.snapshot()).bytes).checkpoint);
    require(marker_reopened.snapshot()->objects.front().note_marker==marker,"DOCX lost authored marker appearance");
    const auto valid=d.snapshot();auto invalid_marker=marker;invalid_marker.style.family="\xff";
    rejects([&] {d.edit("Invalid marker font",[&](Edit& e) {e.set_note_marker(note,invalid_marker);});});
    require(d.snapshot()==valid,"Invalid marker UTF-8 published state");
    auto invalid_state=*valid;invalid_state.objects.front().note_marker=invalid_marker;
    rejects([&] {validate_structure(invalid_state);});
    auto broken=encoded;broken.pop_back();rejects([&] {typelior::decode_checkpoint(broken);});
}
}
int main() {
    try {order_styles_and_history();typing_appearance();page_policy_and_validation();recovery_and_docx();std::cout<<"PASS note numbering/appearance: reading order, independent counters, styles, typing isolation, context, history, DOCX and recovery\n";}
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
