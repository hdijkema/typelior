// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include <FL/Fl.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <cmath>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
struct Input {
    int x=Fl::e_x,y=Fl::e_y,key=Fl::e_keysym,state=Fl::e_state;
    ~Input() { Fl::e_x=x; Fl::e_y=y; Fl::e_keysym=key; Fl::e_state=state; }
};
}
// Drive the production canvas event path, never a system mouse or user document.
// Layout publication is bounded; every synthetic authored change is undone.
void Application::test_table_resizing(const char* capture) {
    (void)capture;
#ifdef TYPELIOR_PAGED_PREVIEW
    Input input;
    auto* canvas=active_->child(0);
    const auto state=document_->snapshot();
    const auto id=find_story(*state,paragraph_story(*state,active_->selected_paragraph())).owner;
    const auto selected=active_->selection();
    const auto original_zoom=active_->zoom(),original_x=active_->scroll_x(),original_y=active_->scroll_y();
    auto wait=[&] {
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<deadline) Fl::wait(.01);
        active_->refresh(); require(bool(active_->layout()),"Resize layout did not publish");
    };
    auto start=[&] {
        const auto layout=active_->layout();
        for(std::size_t page=0;page<layout->pages.size();++page) for(const auto& cell:layout->pages[page].cells)
            if(cell.table==id && cell.row==0 && cell.column==0) {
                const auto rect=active_->page_rectangle(page); const double scale=active_->zoom()/15;
                Fl::e_x=static_cast<int>(std::round(rect.x+(cell.left+cell.width)*scale));
                Fl::e_y=static_cast<int>(std::round(rect.y+(cell.top+cell.height/2)*scale));
                Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1;
                canvas->handle(FL_PUSH); return;
            }
        throw std::runtime_error("Missing table separator fixture");
    };
    for(double zoom : {.75,1.,1.5}) {
        active_->zoom(zoom); active_->scroll_to(0,0); wait();
        const auto before=document_->snapshot();
        start(); Fl::e_x+=24; canvas->handle(FL_DRAG);
        require(document_->snapshot()==before,"Dragging published intermediate document edits");
#ifdef TYPELIOR_TEST_CAPTURE
        if(capture && zoom==1.) {
            Fl::flush();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
            require(image && !fl_write_png((std::string(capture)+".column-guide.png").c_str(),image.get()),"Cannot capture column resize guide");
        }
#endif
        canvas->handle(FL_RELEASE); wait();
        const auto widths=find_table(*document_->snapshot(),id).column_widths;
#ifdef TYPELIOR_TEST_CAPTURE
        if(capture && zoom==1.) {
            Fl::flush();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
            require(image && !fl_write_png((std::string(capture)+".column-resized.png").c_str(),image.get()),"Cannot capture resized columns");
        }
#endif
        require(widths.size()==2 && widths[0]>widths[1],"Separator drag did not resize adjacent columns");
        require(active_->selection().last.position.paragraph==selected.last.position.paragraph &&
            active_->selection().last.position.byte_offset==selected.last.position.byte_offset,"Resize moved the text selection");
        document_->undo(); wait(); require(find_table(*document_->snapshot(),id).column_widths.empty(),"Resize did not undo in one step");
        document_->redo(); wait(); require(find_table(*document_->snapshot(),id).column_widths==widths,"Resize Redo changed widths");
        document_->undo(); wait();
    }
    active_->zoom(1); active_->scroll_to(0,0); wait();
    start(); Fl::e_x+=20; canvas->handle(FL_DRAG); canvas->handle(FL_RELEASE); wait();
    execute(automatic_columns); wait();
    require(find_table(*document_->snapshot(),id).column_widths.empty(),"Automatic widths command did not reset the table");
    document_->undo(); wait(); require(!find_table(*document_->snapshot(),id).column_widths.empty(),"Automatic widths did not undo");
    document_->undo(); wait();
    auto before=document_->snapshot(); start(); Fl::e_x+=30; canvas->handle(FL_DRAG);
    Fl::e_keysym=FL_Escape; Fl::e_state=0; canvas->handle(FL_KEYDOWN); canvas->handle(FL_RELEASE);
    require(document_->snapshot()==before,"Escape committed a cancelled column drag");
    for(bool refresh_first : {false,true}) {
        start(); Fl::e_x+=20; canvas->handle(FL_DRAG);
        document_->edit("Concurrent resize fixture",[](Edit& edit) { edit.insert({1,0},"concurrent "); });
        const auto changed=document_->snapshot();
        if(refresh_first) active_->refresh();
        canvas->handle(FL_RELEASE);
        require(document_->snapshot()==changed && find_table(*changed,id).column_widths.empty(),"Stale drag overwrote a newer revision");
        document_->undo(); wait(); require(active_->error().empty(),"Stale-drag error did not clear after current layout");
    }
    active_->editable(false); before=document_->snapshot(); bool rejected=false;
    try { active_->set_table_column_widths(id,{3000,3000}); } catch(const std::logic_error&) { rejected=true; }
    active_->editable(true); require(rejected && document_->snapshot()==before,"Read-only width command edited the document");
    active_->zoom(original_zoom); active_->scroll_to(original_x,original_y); wait();
#else
    (void)capture;
#endif
}
