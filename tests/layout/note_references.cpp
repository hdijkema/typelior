// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <turjan/text_editor.h>
#include <turjan/notes.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Positive layout controls use the same pinned font as the negative note case.
void note_layout_rejects(Snapshot state,const std::vector<FontBinding>& fonts) {
    validate_structure(*state);
    bool rejected=false;
    try {(void)layout_document(state,fonts);} catch(const std::invalid_argument&) {rejected=true;}
    require(rejected,"Unsupported note flow became silently rendered");
}
}
// Compile/link the public note API through installed core/layout packages, while
// retaining explicit renderer rejection until note geometry is implemented.
int main(int argc,char** argv) {
    try {
        require(argc==2,"Supply the pinned font");
        std::ifstream input(argv[1],std::ios::binary);
        const FontFace face(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(input),{}});
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{face}}};
        auto d=std::make_shared<Document>();d->edit("Baseline",[](Edit& e) {e.insert({1,0},"Before after");});
        const auto baseline=layout_document(d->snapshot(),fonts);
        require(baseline.issues.empty() && baseline.pages.size()==1 && baseline.pages.front().lines.size()==1,"Plain layout control failed");
        ObjectId note=0;ParagraphId body=0;
        d->edit("Installed note API",[&](Edit& e) {
            note=e.insert_note({1,6},AnchoredKind::endnote);
            body=find_story(e.state(),find_object(e.state(),note).content).blocks.front().id;
            e.insert({body,0},"Note text");
        });
        require(find_object(*d->snapshot(),note).inline_reference,"Installed aggregate/library mismatch");
        auto labels=note_labels(*d->snapshot());
        require(labels.size()==1 && labels.front().text=="i" && labels.front().reference_style.script==ScriptPosition::superscript,"Installed numbering/style projection is wrong");
        d->edit("Installed note settings",[](Edit& e) {auto s=e.state().notes;s.endnotes.format=NoteNumberFormat::upper_roman;s.endnotes.start=9;e.set_note_settings(s);});
        require(note_labels(*d->snapshot()).front().text=="IX","Installed note policy command failed");
        const auto stops=editing_boundaries(*d->snapshot(),1);
        require(std::binary_search(stops.begin(),stops.end(),6) && std::binary_search(stops.begin(),stops.end(),9),"Installed source sides are missing");
        note_layout_rejects(d->snapshot(),fonts);
        TextEditor editor(d);editor.select({{{1,6}},{{1,6}}});editor.move_horizontal(1,false);
        require(editor.selection().last.position.byte_offset==9,"Installed editor did not cross one atom");
        editor.erase_backward();
        require(d->snapshot()->objects.empty() && d->snapshot()->bookmarks.empty() && find_paragraph(*d->snapshot(),1).text=="Before after","Installed deletion lost body/ownership");
        const auto after=layout_document(d->snapshot(),fonts);
        require(after.issues.empty() && after.pages.size()==1 && after.pages.front().lines.size()==1 &&
            after.pages[0].lines[0].width==baseline.pages[0].lines[0].width,"Removing a note changed ordinary geometry");
        require(d->undo() && find_object(*d->snapshot(),note).inline_reference,"Installed Undo lost reference identity");
        auto late=d->track({{{body,1}},{{body,3}}});
        require(d->redo() && late.value().first.position.paragraph==1,"Redo left a late note range dangling");
        require(d->undo() && late.value().first.position.paragraph==body && late.value().last.position.byte_offset==3 &&
            editor.selection().last.position.byte_offset==9,"Undo lost late range/editor source sides");
        note_layout_rejects(d->snapshot(),fonts);
        std::cout<<"PASS installed note API: source sides, deletion/Undo/Redo, late ranges and conservative layout admission\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
