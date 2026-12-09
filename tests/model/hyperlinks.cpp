// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/document.h>
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool v,const char* text) {if(!v) throw std::runtime_error(text);}
template<class F> void rejects(F action) {bool failed=false;try {action();}catch(const std::invalid_argument&) {failed=true;}require(failed,"Invalid link accepted");}
}
// All fixture content is synthetic; link data never triggers an external launch.
int main() {
    try {
        auto d=std::make_shared<Document>();TextEditor editor(d);
        editor.insert("A cafe\xcc\x81 B");const auto text=find_paragraph(*d->snapshot(),1).text;
        d->edit("Link",[](Edit& e) {e.set_hyperlink(1,2,8,"mailto:example@example.invalid","Mail");});
        const auto initial=d->snapshot();const auto& p=find_paragraph(*initial,1);
        require(hyperlink_at(p,2) && hyperlink_at(p,7) && !hyperlink_at(p,8),"Link hit is not half-open");
        require(p.text==text && p.characters.empty(),"Link metadata changed authored text/appearance");
        d->edit("Same link",[](Edit& e) {e.set_hyperlink(1,2,8,"mailto:example@example.invalid","Mail");});require(d->snapshot()==initial,"Equal link added history");
        d->edit("Inside typing",[](Edit& e) {e.insert({1,3},"x");});
        require(find_paragraph(*d->snapshot(),1).hyperlinks[0].last==9,"Typing inside lost link target");d->undo();
        d->edit("Edge typing",[](Edit& e) {e.insert({1,2},"x");});
        require(find_paragraph(*d->snapshot(),1).hyperlinks[0].first==3,"Start-edge typing became linked");d->undo();
        d->edit("End typing",[](Edit& e) {e.insert({1,8},"x");});
        require(find_paragraph(*d->snapshot(),1).hyperlinks[0].last==8,"End-edge typing became linked");d->undo();
        ParagraphId second=0;d->edit("Split link",[&](Edit& e) {second=e.split_paragraph({1,4});});
        require(find_paragraph(*d->snapshot(),1).hyperlinks[0].last==4 && find_paragraph(*d->snapshot(),second).hyperlinks[0].first==0,"Split did not retain both link fragments");
        d->edit("Join link",[&](Edit& e) {e.join_paragraphs(1,second);});
        require(find_paragraph(*d->snapshot(),1).hyperlinks==p.hyperlinks,"Join did not coalesce original semantic link");
        d->edit("Case mapping",[](Edit& e) {e.change_case(1,0,find_paragraph(e.state(),1).text.size(),CaseChange::upper);});
        require(find_paragraph(*d->snapshot(),1).hyperlinks.size()==1,"Case conversion lost semantic link");d->undo();
        d->edit("Unlink middle",[](Edit& e) {e.set_hyperlink(1,3,4,{});});
        require(find_paragraph(*d->snapshot(),1).hyperlinks.size()==2,"Partial unlink lost untouched fragments");d->undo();
        d->edit("Delete link text",[](Edit& e) {e.erase(1,2,8);});require(find_paragraph(*d->snapshot(),1).hyperlinks.empty(),"Deleting full text retained empty link");d->undo();
        const auto before=d->snapshot();
        rejects([&] {d->edit("Bad scalar",[](Edit& e) {e.set_hyperlink(1,7,8,"https://example.invalid");});});
        rejects([&] {d->edit("Bad target",[](Edit& e) {e.set_hyperlink(1,2,8,"bad\ntarget");});});
        require(d->snapshot()==before,"Invalid link published partial state");
        auto state=std::make_shared<DocumentState>(*before);auto bad=std::make_shared<Paragraph>(*state->paragraphs[0]);bad->hyperlinks[0].last=999;state->paragraphs[0]=bad;
        rejects([&] {Document invalid({state,d->checkpoint().next_id});});
        Document recovered(d->checkpoint());require(find_paragraph(*recovered.snapshot(),1).hyperlinks==p.hyperlinks,"Checkpoint lost hyperlink metadata");
        std::cout<<"PASS semantic hyperlink ranges, UTF-8, edit boundaries, split/join/case, partial unlink, Undo and validation\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
