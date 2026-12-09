// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#if defined(TYPELIOR_PAGED_PREVIEW) && defined(TYPELIOR_TEST_CAPTURE)
#include <FL/Fl.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Window.H>
#include <chrono>
#include <iostream>
using namespace turjan;
namespace {
Fl_Widget* control(Fl_Group& group,const char* label) {
    for(int i=0;i<group.children();++i) {auto* w=group.child(i);if(w->label() && std::string_view(w->label())==label)return w;if(auto* child=dynamic_cast<Fl_Group*>(w))if(auto* found=control(*child,label))return found;}
    return nullptr;
}
}
// Real modal workflow with test-owned state. No URI activation or system clipboard.
void Application::test_hyperlinks() {
    const auto before=document_->snapshot();const auto selection=active_->selection();
    document_->edit("Synthetic link text",[](Edit& e) {e.insert({1,0},"Mail link text");});
    const auto ready=[&] {
        const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<end)Fl::wait(.005);
        if(!session_->result())throw std::runtime_error("Hyperlink UI layout did not finish");active_->refresh();
    };
    ready();active_->select({{{1,0}},{{1,4}}});
    auto dialog=[&](bool cancel) {
        struct Probe {bool cancel;};Probe probe{cancel};
        Fl::add_timeout(.02,[](void* data) {
            auto& probe=*static_cast<Probe*>(data);auto* modal=Fl::modal();
            if(!modal)throw std::runtime_error("Missing hyperlink dialog");
            auto* address=dynamic_cast<Fl_Input*>(control(*modal,"Address"));if(!address)throw std::runtime_error("Missing link address");address->value("mailto:example@example.invalid");
            control(*modal,probe.cancel ? "Cancel" : "OK")->do_callback();
        },&probe);
        std::cerr<<"Hyperlink UI: "<<(cancel ? "Cancel" : "OK")<<"\n";
        const auto original=document_->snapshot();hyperlink_dialog();
        if(cancel && document_->snapshot()!=original)throw std::runtime_error("Cancelled link dialog edited source");
    };
    for(bool cancel:{true,false}) dialog(cancel);
    ready();const auto* link=hyperlink_at(find_paragraph(*document_->snapshot(),1),1);
    if(!link || link->target!="mailto:example@example.invalid")throw std::runtime_error("Native link dialog lost target");
    active_->select({{{1,1}},{{1,1}}});remove_hyperlink();
    if(!find_paragraph(*document_->snapshot(),1).hyperlinks.empty())throw std::runtime_error("Native unlink retained target");
    execute(undo);ready();if(!hyperlink_at(find_paragraph(*document_->snapshot(),1),1))throw std::runtime_error("Native unlink Undo lost target");
    document_->undo();document_->undo();ready();active_->select(selection);
    if(find_paragraph(*document_->snapshot(),1).text!=find_paragraph(*before,1).text || !find_paragraph(*document_->snapshot(),1).hyperlinks.empty())throw std::runtime_error("Hyperlink probe did not restore original text");
    // Imported scalar-aligned links can end inside a combining grapheme. Editing
    // retains their exact semantic range while the visible selection encloses it.
    document_->edit("Combining link",[](Edit& e) {e.insert({1,0},"e\xcc\x81 ");e.set_hyperlink(1,0,1,"https://example.invalid");});
    ready();active_->select({{{1,0}},{{1,0}}});dialog(false);ready();
    const auto combined=active_->selection();
    if(combined.first.position.byte_offset!=0 || combined.last.position.byte_offset!=3 || find_paragraph(*document_->snapshot(),1).hyperlinks.front().last!=1)
        throw std::runtime_error("Scalar link edit lost semantic or grapheme bounds");
    document_->undo();document_->undo();ready();active_->select(selection);
}
#endif
