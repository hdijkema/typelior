// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include <fltk_utils/size_grid.h>
#include <fltk_utils/optional_number.h>
#include <fltk_ribbon/ribbon.h>
#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
Fl_Widget* control(Fl_Group& group,const char* caption) {
    for(int i=0;i<group.children();++i) { auto* child=group.child(i);
        if((child->tooltip() && std::string_view(child->tooltip())==caption) || (child->label() && std::string_view(child->label())==caption && !child->as_group())) return child;
        if(auto* nested=child->as_group()) if(auto* result=control(*nested,caption)) return result;
    } return nullptr;
}
struct Numeric {
    bool accept=false,seen=false;
    static void choose(void* data) {
        auto& self=*static_cast<Numeric*>(data); auto* modal=Fl::modal(); require(modal && !Fl::grab(),"Numeric insertion retained palette grab"); self.seen=true;
        auto* rows=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Rows")); auto* columns=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Columns")); require(rows && columns,"Numeric insertion fields missing"); rows->value(17); columns->value(2);
        auto* decision=control(*modal,self.accept ? "OK" : "Cancel"); require(decision,"Numeric insertion decision missing"); decision->do_callback();
    }
};
struct Picker {
    int action=0; Numeric* numeric=nullptr; const char* capture=nullptr;
    static void choose(void* data) {
        auto& self=*static_cast<Picker*>(data); auto* popup=Fl::grab(); require(popup && Fl::modal()==popup,"Ribbon size grid missing native popup");
        fltk_utils::SizeGrid* grid=nullptr; Fl_Button* more=nullptr;
        for(int i=0;i<popup->children();++i) { if(auto* g=dynamic_cast<fltk_utils::SizeGrid*>(popup->child(i))) grid=g; if(auto* b=dynamic_cast<Fl_Button*>(popup->child(i))) more=b; }
        require(grid && more,"Ribbon size grid controls missing");
        const int x=Fl::e_x,y=Fl::e_y; Fl::e_x=grid->x()+grid->w()/4; Fl::e_y=grid->y()+grid->h()*3/16;
        grid->handle(FL_MOVE); Fl::e_x=x; Fl::e_y=y; popup->redraw(); Fl::check();
#ifdef TYPELIOR_TEST_CAPTURE
        if(self.capture) { Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h())); require(image && !fl_write_png(self.capture,image.get()),"Cannot capture ribbon insertion grid"); }
#endif
        if(self.action==2) { Fl::add_timeout(.02,Numeric::choose,self.numeric); more->do_callback(); return; }
        const auto key=Fl::e_keysym; Fl::e_keysym=self.action==1 ? FL_Enter : FL_Escape;
        if(self.action==1) grid->handle(FL_KEYDOWN); else popup->handle(FL_KEYDOWN); Fl::e_keysym=key;
    }
};
}
// Test-owned native palettes/dialogs and private insertion preflight. No clipboard
// or recovery IO; every accepted insertion must be exactly one undoable command.
void Application::test_table_insertion(const char* capture) {
    auto ready=[&] { const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(5); while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.01); require(bool(session_->result()),"Insertion layout did not publish"); active_->refresh(); };
    const auto saved=active_->selection(); const auto state=document_->snapshot(); const auto at=Position{1,find_paragraph(*state,1).text.size()};
    active_->select({{at},{at}}); auto* previous=ribbon_->selected();
    for(auto* parent=table_size_menu_->parent();parent;parent=parent->parent()) if(auto* page=dynamic_cast<fltk_ribbon::Page*>(parent)) { ribbon_->select(*page); page->reveal(*table_size_menu_); break; }
    Fl::check();
    for(bool dark:{false,true}) {
        theme(dark); const auto before=document_->snapshot(); const auto file=capture ? std::string(capture)+(dark ? ".size-picker-dark.png" : ".size-picker-light.png") : std::string{};
        Picker cancel{0,nullptr,capture ? file.c_str() : nullptr}; Fl::add_timeout(.02,Picker::choose,&cancel); execute(table_picker); Fl::remove_timeout(Picker::choose,&cancel);
        require(document_->snapshot()==before && !Fl::grab(),"Size hover/Cancel authored content or retained grab");
        Picker pick{1}; Fl::add_timeout(.02,Picker::choose,&pick); execute(table_picker); Fl::remove_timeout(Picker::choose,&pick); ready();
        const auto& table=document_->snapshot()->tables.back(); require(table.rows==2 && table.columns==3 && document_->snapshot()->tables.size()==before->tables.size()+1,"Grid choice did not insert requested dimensions");
        document_->undo(); ready(); require(document_->snapshot()->tables.size()==before->tables.size(),"Grid insertion was not one Undo"); active_->select({{at},{at}});
    }
    theme(false);
    Numeric cancel; const auto before=document_->snapshot(); Fl::add_timeout(.02,Numeric::choose,&cancel); execute(table_insert); Fl::remove_timeout(Numeric::choose,&cancel); require(cancel.seen && document_->snapshot()==before,"Numeric Cancel authored content");
    Numeric exact{true}; Picker more{2,&exact}; Fl::add_timeout(.02,Picker::choose,&more); execute(table_picker); Fl::remove_timeout(Picker::choose,&more); Fl::remove_timeout(Numeric::choose,&exact); ready();
    require(exact.seen && document_->snapshot()->tables.back().rows==17 && document_->snapshot()->tables.back().columns==2,"Further action did not insert beyond the visible grid"); document_->undo(); ready(); active_->select({{at},{at}});
    const auto guarded=document_->snapshot(); bool width_rejected=false; try { insert_table(1,64); } catch(const std::invalid_argument&) { width_rejected=true; }
    require(width_rejected && document_->snapshot()==guarded,"Incompatible insertion width published a broken table");
    active_->editable(false); execute(table_insert); execute(table_picker); require(document_->snapshot()==guarded && !Fl::modal() && !Fl::grab(),"Readonly insertion opened a dialog or changed content"); active_->editable(true);
    ribbon_->select(*previous); active_->select(saved);
}
#endif
