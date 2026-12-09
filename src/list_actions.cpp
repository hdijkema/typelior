// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include <algorithm>
using namespace turjan;
// Reuse existing paragraph scope/transactions. Lists own counters; ordinary
// paragraph properties continue to own indentation and named-style behavior.
void Application::numbering_command(Command command) {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();auto targets=format_targets();if(targets.empty()) return;
    const auto& first=find_paragraph(*state,targets.front());
    auto kind=command==list_bullets ? ListKind::bullet : ListKind::decimal;
    if((command==list_restart || command==list_continue) && first.list) kind=find_list(*state,first.list).kind;
    bool remove=command==list_none;
    if(command==list_bullets || command==list_numbered) remove=std::all_of(targets.begin(),targets.end(),[&](auto id) {
        const auto list=find_paragraph(*state,id).list;return list && find_list(*state,list).kind==kind;
    });
    const auto& blocks=find_story(*state,paragraph_story(*state,first.id)).blocks;
    const auto begin=std::find(blocks.begin(),blocks.end(),Block{BlockKind::paragraph,first.id});
    ObjectId previous=0;
    for(auto at=begin;at!=blocks.begin();) {
        --at;if(at->kind==BlockKind::table) break;
        const auto list=find_paragraph(*state,at->id).list;
        if(list && (command==list_continue || find_list(*state,list).kind==kind)) {previous=list;break;}
        if(command!=list_continue) break;
    }
    if(command==list_continue && !previous) throw std::invalid_argument("No preceding list to continue");
    if(command==list_continue || command==list_restart) {
        auto at=std::find(blocks.begin(),blocks.end(),Block{BlockKind::paragraph,targets.back()});
        if(at!=blocks.end()) for(++at;at!=blocks.end() && at->kind==BlockKind::paragraph && first.list && find_paragraph(*state,at->id).list==first.list;++at)
            targets.push_back(at->id);
    }
    active_->editor().break_group();
    document_->edit(state->revision,"List formatting",[&](Edit& edit) {
        ObjectId list=0;
        if(!remove) {
            if(command==list_restart) {
                const auto pattern=first.list ? find_list(*state,first.list).pattern : std::string{};
                list=edit.add_list(kind,1,pattern);
            } else if(command==list_continue) list=previous;
            else if(first.list && find_list(*state,first.list).kind==kind) list=first.list;
            else list=previous ? previous : edit.add_list(kind);
        }
        for(auto id:targets) {
            const auto& p=find_paragraph(*state,id);auto style=p.style;
            if(remove && p.list) {
                if(style.layout.left_indent==720 && style.layout.first_line_indent==-360) style.layout.left_indent=0;
                style.layout.first_line_indent=0;
            } else if(!remove && !p.list && !style.layout.first_line_indent) {
                style.layout.left_indent=std::max<Twips>(720,style.layout.left_indent);style.layout.first_line_indent=-360;
            }
            if(style!=p.style) {style.layout_origin=StyleOrigin::direct;edit.set_style(id,style);}
            edit.set_paragraph_list(id,list);
        }
    });
    active_->focus_editor();
}
#endif
