// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#if defined(TYPELIOR_PAGED_PREVIEW) && defined(TYPELIOR_TEST_CAPTURE)
#include <FL/Fl.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Tabs.H>
#include <chrono>
using namespace turjan;
namespace {
Fl_Choice* selector(Fl_Group& group) {
    for(int i=0;i<group.children();++i) {
        auto* child=group.child(i);
        if(child->tooltip() && std::string_view(child->tooltip())=="Ligature policy") return dynamic_cast<Fl_Choice*>(child);
        if(auto* nested=dynamic_cast<Fl_Group*>(child)) if(auto* field=selector(*nested)) return field;
    }
    return nullptr;
}
Fl_Widget* button(Fl_Group& group,const char* label) {
    for(int i=0;i<group.children();++i) {
        auto* child=group.child(i);if(child->label() && std::string_view(child->label())==label)return child;
        if(auto* nested=dynamic_cast<Fl_Group*>(child))if(auto* found=button(*nested,label))return found;
    }
    return nullptr;
}
}
// Actual native Font/Advanced Cancel, explicit standard-contextual and none.
// The outer DOCX wrapper owns input isolation and synthetic application state.
void Application::test_ligatures() {
    const auto source=document_->snapshot();const auto selection=active_->selection();
    document_->edit("Ligature UI text",[](Edit& e) {e.insert({1,0},"office affinity ");});
    auto ready=[&] {
        const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<end)Fl::wait(.005);
        if(!session_->result())throw std::runtime_error("Ligature UI layout did not finish");active_->refresh();
    };
    ready();active_->select({{{1,0}},{{1,6}}});
    for(int action:{0,1,2}) {
        struct Probe {int action;};Probe probe{action};
        Fl::add_timeout(.02,[](void* data) {
            const auto action=static_cast<Probe*>(data)->action;auto* modal=Fl::modal();if(!modal)throw std::runtime_error("Missing Font dialog");
            auto* field=selector(*modal);if(!field)throw std::runtime_error("Missing ligature selector");
            auto* tabs=dynamic_cast<Fl_Tabs*>(field->parent()->parent());if(!tabs)throw std::runtime_error("Ligatures outside Font tabs");tabs->value(field->parent());
            field->value(action==2 ? 1 : 4);field->do_callback();
            auto* finish=button(*modal,action==0 ? "Cancel" : "OK");if(!finish)throw std::runtime_error("Missing Font dialog action");finish->do_callback();
        },&probe);
        const auto before=document_->snapshot();font_dialog();ready();
        if(!action && document_->snapshot()!=before)throw std::runtime_error("Cancelled ligatures edited source");
        if(action && character_style_at(find_paragraph(*document_->snapshot(),1),1).ligatures!=(action==2 ? LigatureMode::none : LigatureMode::standard_contextual))throw std::runtime_error("Font dialog lost ligature choice");
    }
    document_->undo();document_->undo();document_->undo();ready();active_->select(selection);
    if(find_paragraph(*document_->snapshot(),1).text!=find_paragraph(*source,1).text || find_paragraph(*document_->snapshot(),1).characters!=find_paragraph(*source,1).characters)throw std::runtime_error("Ligature probe did not restore source");
}
#endif
