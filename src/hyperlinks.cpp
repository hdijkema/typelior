// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#include <turjan/notes.h>
#ifdef TYPELIOR_PAGED_PREVIEW
#include "property_dialog.h"
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl.H>
#include <FL/filename.H>
#include <fltk_css.h>
#include <algorithm>
using namespace turjan;
// Activation policy belongs to the host; document import/painting never calls it.
void Application::open_hyperlink(std::string target) {
    if(target.starts_with("#")) {
        for(const auto& bookmark:document_->snapshot()->bookmarks) if(bookmark.name==target.substr(1)) {active_->select(bookmark.range);active_->focus_editor();return;}
        fl_alert("%s",presentation_.tr("The link target was not found.").c_str());return;
    }
    auto scheme=target.substr(0,target.find(':'));
    for(auto& c:scheme) if(c>='A' && c<='Z') c=static_cast<char>(c-'A'+'a');
    if(scheme!="https" && scheme!="http" && scheme!="mailto") {
        fl_alert("%s",presentation_.tr("This link type cannot be opened here.").c_str());return;
    }
    char error[512]{};
    if(!fl_open_uri(target.c_str(),error,sizeof(error))) fl_alert("%s",presentation_.tr("The link could not be opened.").c_str());
}
// One native private draft changes only a scalar-aligned paragraph range. A
// caret inside a link edits that whole link; a selected range creates/replaces it.
void Application::hyperlink_dialog() {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();const auto selection=active_->selection();
    if(selection.first.position.paragraph!=selection.last.position.paragraph) {
        fl_alert("%s",presentation_.tr("Select link text within one paragraph.").c_str());return;
    }
    const auto id=selection.first.position.paragraph;const auto& p=find_paragraph(*state,id);
    auto first=std::min(selection.first.position.byte_offset,selection.last.position.byte_offset);
    auto last=std::max(selection.first.position.byte_offset,selection.last.position.byte_offset);
    const auto* existing=hyperlink_at(p,first);
    if(first==last && existing) {first=existing->first;last=existing->last;}
    using namespace typelior::property_ui;
    Dialog form(540,230,"Hyperlink",presentation_);
    auto* label=input(100,24,416,"Text",presentation_);const auto original=p.text.substr(first,last-first);label->value(original.c_str());
    auto* address=input(100,64,416,"Address",presentation_);address->maximum_size(32768);address->value(existing ? existing->target.c_str() : "https://");
    auto* tip=input(100,104,416,"Tooltip",presentation_);tip->maximum_size(32768);if(existing) tip->value(existing->tooltip.c_str());
    form.show(presentation_,dark_);address->take_focus();
    while(form.accepted()) try {
        const std::string text=label->value(),target=address->value(),tooltip=tip->value();
        if(text.empty() || target.empty()) throw std::invalid_argument("Enter link text and an address.");
        const auto resulting=p.text.substr(0,first)+text+p.text.substr(last);
        const auto boundaries=grapheme_boundaries(resulting);
        const auto selected_first=*std::prev(std::upper_bound(boundaries.begin(),boundaries.end(),first));
        const auto selected_last=*std::lower_bound(boundaries.begin(),boundaries.end(),first+text.size());
        document_->edit(state->revision,"Edit hyperlink",[&](Edit& edit) {
            if(text!=original) {edit.erase(id,first,last);edit.insert({id,first},text);}
            edit.set_hyperlink(id,first,first+text.size(),target,tooltip);
            if(!existing) {CharacterFormatPatch style;style.color=0x0563c1;style.underline=TextLine::single;edit.format_characters(id,first,first+text.size(),style);}
        });
        // Canonical selection is valid immediately; the view's geometry follows
        // asynchronously. Do not select through stale page coordinates here.
        active_->editor().select({{{id,selected_first}},{{id,selected_last}}});active_->refresh();active_->focus_editor();return;
    } catch(const std::exception& error) {if(smoke_) throw;form.error(error,presentation_);}
}
void Application::remove_hyperlink() {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();const auto at=active_->selection().first.position;
    const auto* link=hyperlink_at(find_paragraph(*state,at.paragraph),at.byte_offset);if(!link) return;
    const auto value=*link;document_->edit(state->revision,"Remove hyperlink",[&](Edit& edit) {edit.set_hyperlink(at.paragraph,value.first,value.last,{});});
    active_->editor().break_group();active_->focus_editor();
}
// Generic content menus precede table fallback. Widgets/URLs are never retained
// across a popup; dispatch rechecks source identity and native widget lifetime.
void Application::configure_content_context(fltk_writer::Fl_Paged_Writer_View& view) {
    view.hyperlink_activation([this](auto& source,const auto& link) {active_=&source;open_hyperlink(link.target);});
    view.context_menu([this](auto& source,const auto& context) {
        const auto& p=find_paragraph(*context.state,context.at.paragraph);const auto* link=hyperlink_at(p,context.at.byte_offset);
        auto field=std::find_if(context.state->fields.begin(),context.state->fields.end(),[&](const auto& f) {return f.inline_value && (f.control || f.date) && f.at.position.paragraph==p.id && f.at.position.byte_offset==context.at.byte_offset;});
        if(field==context.state->fields.end()) field=std::find_if(context.state->fields.begin(),context.state->fields.end(),[&](const auto& f) {return f.inline_value && (f.control || f.date) && f.at.position.paragraph==p.id && context.at.byte_offset>f.at.position.byte_offset && context.at.byte_offset<=f.at.position.byte_offset+note_reference_character.size();});
        const auto control_id=field==context.state->fields.end() ? FieldId{0} : field->id;
        const auto jump=note_navigation_target(*context.state,context.at);
        const auto& owner=find_story(*context.state,paragraph_story(*context.state,context.at.paragraph));
        if(!link && !jump && !control_id && owner.kind!=StoryKind::body) return false;
        active_=&source;const auto target=link ? link->target : std::string{};
        const auto selected=source.editor().selected_paragraphs();
        auto first=std::size_t{0},last=p.text.size();
        if(const auto blocks=source.editor().block_selection()) {
            if(blocks->first_position.paragraph==p.id) first=blocks->first_position.byte_offset;
            if(blocks->last_position.paragraph==p.id) last=blocks->last_position.byte_offset;
        } else if(!source.editor().table_selection()) {
            auto range=source.selection();
            if(range.first.position.paragraph==range.last.position.paragraph) {
                first=std::min(range.first.position.byte_offset,range.last.position.byte_offset);
                last=std::max(range.first.position.byte_offset,range.last.position.byte_offset);
            } else {
                if(!selected.empty() && range.first.position.paragraph!=selected.front()) std::swap(range.first,range.last);
                if(range.first.position.paragraph==p.id) first=range.first.position.byte_offset;
                if(range.last.position.paragraph==p.id) last=range.last.position.byte_offset;
            }
        }
        if(std::find(selected.begin(),selected.end(),p.id)==selected.end() || first==last || context.at.byte_offset<first || context.at.byte_offset>=last)
            source.select({{context.at},{context.at}});
        Fl_Widget_Tracker alive(&source);auto* parent=Fl_Group::current();Fl_Group::current(nullptr);
        Fl_Menu_Button menu(0,0,1,1);Fl_Group::current(parent);menu.type(Fl_Menu_Button::POPUP3);menu.textsize(13);
        enum {open,edit,remove,address,cut_text,copy_text,paste_text,select_all,navigate_note,edit_value};
        auto add=[&](const char* id,int action,int flags=0) {menu.add(presentation_.tr(id).c_str(),0,nullptr,reinterpret_cast<void*>(static_cast<std::intptr_t>(action)),flags);};
        if(control_id) add("Edit value...",edit_value,source.editable() ? FL_MENU_DIVIDER : FL_MENU_INACTIVE|FL_MENU_DIVIDER);
        if(jump) add(owner.kind==StoryKind::footnote || owner.kind==StoryKind::endnote ? "Return to note reference" : "Go to note",navigate_note,FL_MENU_DIVIDER);
        if(link) {add("Open hyperlink",open);add("Edit hyperlink...",edit,source.editable() ? 0 : FL_MENU_INACTIVE);add("Remove hyperlink",remove,source.editable() ? 0 : FL_MENU_INACTIVE);add("Copy link address",address,FL_MENU_DIVIDER);}
        else add("Hyperlink...",edit,source.editable() ? 0 : FL_MENU_INACTIVE);
        add("Cut",cut_text,source.editable() ? 0 : FL_MENU_INACTIVE);add("Copy",copy_text);add("Paste",paste_text,source.editable() ? 0 : FL_MENU_INACTIVE);add("Select all",select_all);
        presentation_.stylesheet().apply(menu);
        const auto* picked=menu.menu()->popup(context.x,context.y,nullptr,nullptr,&menu);
        if(!picked || alive.deleted() || document_->snapshot()!=context.state) return true;
        const int action=static_cast<int>(picked->argument());
        if(action==edit_value) content_control_dialog(control_id);
        else if(action==navigate_note) {source.select({{*jump},{*jump}});source.focus_editor();status();}
        else if(action==open) open_hyperlink(target);
        else if(action==address) Fl::copy(target.c_str(),static_cast<int>(target.size()),1);
        else if(action==edit || action==remove) {
            if(link) source.select({{context.at},{context.at}});
            if(action==edit) hyperlink_dialog();else remove_hyperlink();
        } else execute(action==cut_text ? cut : action==copy_text ? copy : action==paste_text ? paste : all);
        return true;
    });
}
#endif
