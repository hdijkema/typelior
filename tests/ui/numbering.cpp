// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#if defined(TYPELIOR_PAGED_PREVIEW) && defined(TYPELIOR_TEST_CAPTURE)
#include <FL/Fl.H>
#include <chrono>
using namespace turjan;
// Test-owned host commands through the same entry point as the ribbon/menu.
void Application::test_numbering() {
    const auto source=document_->snapshot();const auto selection=active_->selection();
    auto ready=[&] {
        const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.005);
        if(!session_->result()) throw std::runtime_error("Numbering UI layout did not finish");active_->refresh();
    };
    ready();active_->select({{{1,0}},{{1,0}}});execute(list_numbered);ready();
    const auto list=find_paragraph(*document_->snapshot(),1).list;
    if(!list || find_list(*document_->snapshot(),list).kind!=ListKind::decimal) throw std::runtime_error("Numbering command did not bind a counter");
    bool marker=false;for(const auto& page:session_->result()->pages) for(const auto& line:page.lines) if(line.paragraph==1) for(const auto& run:line.runs) marker|=run.generated;
    if(!marker) throw std::runtime_error("Numbered host paragraph has no painted label");
    const auto second=find_story(*source,body_story).blocks.at(1);
    if(second.kind!=BlockKind::paragraph) throw std::runtime_error("Numbering probe needs two paragraphs");
    active_->select({{{second.id,0}},{{second.id,0}}});execute(list_restart);ready();
    if(find_paragraph(*document_->snapshot(),second.id).list==list) throw std::runtime_error("Restart reused previous counter");
    execute(list_continue);ready();
    if(find_paragraph(*document_->snapshot(),second.id).list!=list) throw std::runtime_error("Continue did not reuse previous counter");
    document_->undo();document_->undo();ready();active_->select({{{1,0}},{{1,0}}});
    execute(list_none);ready();if(find_paragraph(*document_->snapshot(),1).list) throw std::runtime_error("Remove numbering failed");
    execute(undo);ready();if(find_paragraph(*document_->snapshot(),1).list!=list) throw std::runtime_error("Numbering Undo failed");
    execute(list_bullets);ready();if(find_list(*document_->snapshot(),find_paragraph(*document_->snapshot(),1).list).kind!=ListKind::bullet) throw std::runtime_error("Bullet command failed");
    document_->undo();document_->undo();ready();active_->select(selection);
    if(document_->snapshot()->lists!=source->lists || find_paragraph(*document_->snapshot(),1).list!=find_paragraph(*source,1).list) throw std::runtime_error("Numbering probe did not restore source");
}
#endif
