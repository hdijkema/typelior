// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "property_dialog.h"
#include <algorithm>
using namespace turjan;
// Edit a local scalar without deleting its field identity, choices or source atom.
// The expected revision prevents a modal result from overwriting newer source.
void Application::content_control_dialog(FieldId id) {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();const auto field=std::find_if(state->fields.begin(),state->fields.end(),[&](const auto& f) {return f.id==id;});
    if(field==state->fields.end() || (!field->control && !field->date)) return;
    using namespace typelior::property_ui;
    Dialog form(540,field->date ? 210 : 160,"Edit content control",presentation_);
    Fl_Input* value=nullptr;Fl_Choice* list=nullptr;Fl_Input* date=nullptr;
    std::vector<std::string> choices;
    if(field->control && field->control->kind==ControlKind::dropdown) {
        list=choice(160,28,350,"Value",presentation_);choices.push_back(field->cached);
        for(const auto& item:field->control->items) if(std::find(choices.begin(),choices.end(),item.display)==choices.end()) choices.push_back(item.display);
        for(const auto& item:choices) option(*list,item);list->value(0);
    } else {value=input(160,28,350,"Displayed text",presentation_);value->value(field->cached.c_str());}
    if(field->date) {date=input(160,72,350,"Date (YYYY-MM-DD)",presentation_);date->value(field->date->iso.substr(0,10).c_str());}
    form.show(presentation_,dark_);
    while(form.accepted()) try {
        const auto text=list ? choices.at(list->value()) : std::string(value->value());std::optional<std::string> iso;
        if(date) {iso=date->value();if(iso->size()!=10) throw std::invalid_argument("Enter the date as YYYY-MM-DD");*iso+=field->date->iso.size()>10 ? field->date->iso.substr(10) : "T00:00:00Z";}
        document_->edit(state->revision,"Edit content control",[&](Edit& edit) {edit.set_control_value(id,text,iso);});
        active_->editor().break_group();active_->refresh();active_->focus_editor();return;
    } catch(const std::exception& error) {if(smoke_) throw;form.error(error,presentation_);}
}
#endif
