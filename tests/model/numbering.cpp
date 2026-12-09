// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/document.h>
#include <turjan/text_editor.h>
#include "../../src/checkpoint_codec.h"
#include <iostream>
using namespace turjan;
namespace {
void require(bool v,const char* message) {if(!v) throw std::runtime_error(message);}
std::string label(const Document& d,ParagraphId id) {for(const auto& [p,text]:list_labels(*d.snapshot())) if(p==id) return text;return {};}
}
// Canonical counters survive edits/recovery, without inserting marker text.
int main() {
    try {
        auto d=std::make_shared<Document>();ObjectId numbers=0,bullets=0;ParagraphId second=0,third=0;
        d->edit("Lists",[&](Edit& e) {
            numbers=e.add_list(ListKind::decimal,7,"(%1)");bullets=e.add_list(ListKind::bullet);
            e.insert({1,0},"First");e.set_paragraph_list(1,numbers);
            e.append_paragraph("Ordinary gap");second=e.append_paragraph("Second");e.set_paragraph_list(second,numbers);
            third=e.append_paragraph("Bullet");e.set_paragraph_list(third,bullets);
        });
        require(label(*d,1)=="(7)" && label(*d,second)=="(8)" && label(*d,third)=="\xe2\x80\xa2","Independent/interrupted counters changed");
        const auto frozen=d->snapshot();TextEditor editor(d);editor.select({{{second,3}},{{second,3}}});editor.insert("\n");
        const auto next=editor.selection().last.position.paragraph;
        require(find_paragraph(*d->snapshot(),next).list==numbers && label(*d,next)=="(9)","Enter did not continue counter");d->undo();
        editor.select({{{second,0}},{{second,0}}});editor.erase_backward();require(!find_paragraph(*d->snapshot(),second).list,"Backspace at list start did not unlink");d->undo();
        d->edit("Empty item",[&](Edit& e) {e.erase(second,0,find_paragraph(e.state(),second).text.size());});
        editor.select({{{second,0}},{{second,0}}});const auto size=d->snapshot()->paragraphs.size();editor.insert("\n");
        require(!find_paragraph(*d->snapshot(),second).list && d->snapshot()->paragraphs.size()==size,"Empty Enter did not end list");d->undo();d->undo();
        auto payload=typelior::encode_checkpoint(d->checkpoint());Document restored(typelior::decode_checkpoint(payload));
        require(typelior::encode_checkpoint(restored.checkpoint())==payload && label(restored,second)=="(8)","Recovery changed list semantics");
        payload.pop_back();bool rejected=false;try {(void)typelior::decode_checkpoint(payload);}catch(const std::invalid_argument&) {rejected=true;}require(rejected,"Truncated list recovery accepted");
        const auto before=d->snapshot();rejected=false;
        try {d->edit("Invalid chapter pattern",[](Edit& e) {e.add_list(ListKind::decimal,1,"%1.%2");});}catch(const std::invalid_argument&) {rejected=true;}
        require(rejected && d->snapshot()==before,"Invalid definition published source");
        d->edit("Restart",[&](Edit& e) {e.set_paragraph_list(second,e.add_list(ListKind::decimal));});require(label(*d,second)=="1.","Independent restart failed");d->undo();
        require(find_paragraph(*frozen,1).text=="First" && find_paragraph(*frozen,second).text=="Second","Source labels became authored text");
        std::cout<<"PASS lists: independent counters, interruptions, Enter/Backspace/empty exit, history, validation and recovery\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
