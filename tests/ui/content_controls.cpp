// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#if defined(TYPELIOR_PAGED_PREVIEW) && defined(TYPELIOR_TEST_CAPTURE)
#include <FL/Fl.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Window.H>
#include <turjan/docx.h>
#include <chrono>
using namespace turjan;
namespace {
Fl_Widget* control(Fl_Group& group,const char* label) {
    for(int i=0;i<group.children();++i) {
        auto* widget=group.child(i);if(widget->label() && std::string_view(widget->label())==label) return widget;
        if(auto* child=dynamic_cast<Fl_Group*>(widget)) if(auto* found=control(*child,label)) return found;
    }
    return nullptr;
}
}
// Actual modal value editing over an independent, freshly imported fixture.
// Cancel changes nothing; accept and Undo preserve the scalar control identity.
void Application::test_content_controls() {
    const auto before=document_->snapshot();const auto selection=active_->selection();
    Document fixture;FieldId id=0;
    fixture.edit("Local control fixture",[&](Edit& edit) {ParagraphStyle style;style.character.family="Liberation Serif";edit.set_style(1,style);id=edit.insert_field({1,0},FieldKind::cached,"CONTROL","Draft");});
    auto checkpoint=fixture.checkpoint();auto state=std::make_shared<DocumentState>(*checkpoint.state);
    state->fields.front().control=ContentControl{ControlKind::dropdown,"State","local",17,{{"Draft","draft"},{"Final","final"}}};
    checkpoint.state=state;Document typed(checkpoint);
    const auto imported=import_docx(export_docx(typed.snapshot()).bytes,{false,document_->checkpoint().next_id}).checkpoint;
    id=imported.state->fields.front().id;
    document_->edit("Install local control fixture",[&](Edit& edit) {edit.replace_document(imported);});
    auto ready=[&] {
        const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.005);
        if(!session_->result()) throw std::runtime_error("Control UI layout did not finish");active_->refresh();
    };
    ready();
    for(bool cancel:{true,false}) {
        struct Probe {bool cancel;};Probe probe{cancel};
        Fl::add_timeout(.02,[](void* data) {
            const auto& probe=*static_cast<Probe*>(data);auto* modal=Fl::modal();
            if(!modal) throw std::runtime_error("Missing local control dialog");
            auto* choices=dynamic_cast<Fl_Choice*>(control(*modal,"Value"));if(!choices) throw std::runtime_error("Missing control choices");choices->value(1);
            control(*modal,probe.cancel ? "Cancel" : "OK")->do_callback();
        },&probe);
        const auto original=document_->snapshot();content_control_dialog(id);
        if(cancel && document_->snapshot()!=original) throw std::runtime_error("Cancelled control dialog edited source");
    }
    ready();const auto& field=document_->snapshot()->fields.front();
    if(field.id!=id || field.cached!="Final" || !field.control || field.control->items.size()!=2) throw std::runtime_error("Control dialog lost value or metadata");
    document_->undo();ready();if(document_->snapshot()->fields.front().cached!="Draft") throw std::runtime_error("Control value Undo failed");
    document_->undo();ready();active_->select(selection);
    if(document_->snapshot()->paragraphs!=before->paragraphs || document_->snapshot()->fields.size()!=before->fields.size()) throw std::runtime_error("Control UI probe did not restore original source");
}
#endif
