// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include <FL/Fl.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iostream>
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
        if(!session_->result()) throw std::runtime_error("Resize layout did not publish the current revision: "+session_->error());
        active_->refresh(); require(active_->layout() && active_->layout()->document==document_->snapshot(),"Resize retained stale revision geometry");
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
        std::cerr<<"Resize: columns "<<zoom<<std::endl;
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
    std::cerr<<"Resize: reset/history"<<std::endl;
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
    // Horizontal boundaries and corner handles use the same release-only policy.
    auto grab_row=[&](ObjectId table,bool corner) {
        const auto geometry=active_->layout();
        for(std::size_t page=0;page<geometry->pages.size();++page) for(const auto& row:geometry->pages[page].rows)
            if(row.table==table && row.row==(corner ? find_table(*document_->snapshot(),table).rows-1 : 0)) {
                const auto rect=active_->page_rectangle(page); const auto scale=active_->zoom()/15;
                Fl::e_x=static_cast<int>(std::round(rect.x+(row.left+(corner ? row.width : row.width*.25))*scale))+(corner ? 3 : 0);
                Fl::e_y=static_cast<int>(std::round(rect.y+(row.top+row.height)*scale))+(corner ? 3 : 0);
                Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); return;
            }
        throw std::runtime_error("Missing row drag geometry");
    };
    for(auto zoom:{.75,1.,1.5}) {
        std::cerr<<"Resize: rows "<<zoom<<std::endl;
        active_->zoom(zoom); active_->scroll_to(0,0); wait();
        auto old=document_->snapshot(); grab_row(id,false); Fl::e_y+=18; canvas->handle(FL_DRAG);
        require(document_->snapshot()==old,"Row drag published intermediate state"); canvas->handle(FL_RELEASE); wait();
        require(table_row_height(find_table(*document_->snapshot(),id),0).rule==RowHeightRule::minimum,"Row drag did not author height");
        document_->undo(); wait(); require(document_->snapshot()->tables[0].row_heights.empty(),"Row drag did not Undo atomically");
        old=document_->snapshot(); grab_row(id,false); Fl::e_y+=18; canvas->handle(FL_DRAG); Fl::e_keysym=FL_Escape; canvas->handle(FL_KEYDOWN); canvas->handle(FL_RELEASE);
        require(document_->snapshot()==old,"Cancelled row drag committed");
    }
    active_->zoom(1); active_->scroll_to(0,0); wait();
    std::cerr<<"Resize: corner"<<std::endl;
    auto corner_before=document_->snapshot(); grab_row(id,true); Fl::e_x-=32; Fl::e_y+=12; canvas->handle(FL_DRAG);
    require(document_->snapshot()==corner_before,"Whole-table drag published intermediate state"); canvas->handle(FL_RELEASE); wait();
    require(!find_table(*document_->snapshot(),id).column_widths.empty() && !find_table(*document_->snapshot(),id).row_heights.empty(),"Corner drag did not resize both dimensions");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).column_widths.empty() && find_table(*document_->snapshot(),id).row_heights.empty(),"Corner resize did not Undo in one step");
    std::cerr<<"Resize: fit/distribute"<<std::endl;
    active_->select(selected); execute(distribute_rows); wait();
    const auto equal_rows=table_row_heights(*active_->layout(),id);
    require(std::abs(equal_rows[0]-equal_rows[1])<.001,"Row distribution did not equalize geometry"); document_->undo(); wait();
    execute(fit_contents); wait(); require(!find_table(*document_->snapshot(),id).column_widths.empty(),"Content fit did not author columns"); document_->undo(); wait();
    execute(fit_window); wait(); require(find_table(*document_->snapshot(),id).properties.relative_width==10000,"Window fit did not follow parent"); document_->undo(); wait();
    // Innermost separators keep ancestor dimensions stable, with the same
    // revision/Cancel contract as body tables at several viewport zooms.
    std::cerr<<"Resize: nested separator campaign"<<std::endl;
    const auto nested_start=std::chrono::steady_clock::now();
    auto nested_stage=[&](const char* stage) { std::cerr<<"Resize nested: "<<stage<<" +"<<std::chrono::duration<double>(std::chrono::steady_clock::now()-nested_start).count()<<"s"<<std::endl; };
    nested_stage("insert");
    ObjectId nested=0;
    const auto parent_owner=find_table(*document_->snapshot(),id).cells[0];
    document_->edit("Nested resize fixture",[&](Edit& edit) {
        nested=edit.insert_table(parent_owner,1,2,2);
        for(std::size_t row=0;row<2;++row) edit.set_table_row_height(nested,row,{RowHeightRule::minimum,600});
        for(auto owner:find_table(edit.state(),nested).cells) edit.insert({find_story(edit.state(),owner).blocks.front().id,0},"N");
    }); nested_stage("layout after insert"); wait();
    for(auto zoom:{.75,1.,1.5}) {
        std::cerr<<"Resize nested zoom: "<<zoom<<std::endl;
        active_->zoom(zoom); active_->scroll_to(0,0); wait();
        const auto snapshot=document_->snapshot(); const auto geometry=active_->layout();
        const auto box=std::find_if(geometry->pages[0].cells.begin(),geometry->pages[0].cells.end(),[&](const auto& cell) { return cell.table==nested && cell.row==0 && cell.column==0; });
        require(box!=geometry->pages[0].cells.end(),"Nested separator geometry missing"); const auto page=active_->page_rectangle(0);
        Fl::e_x=static_cast<int>(std::round(page.x+(box->left+box->width)*active_->zoom()/15));
        Fl::e_y=static_cast<int>(std::round(page.y+(box->top+box->height/2)*active_->zoom()/15)); Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1;
        nested_stage("push"); canvas->handle(FL_PUSH); nested_stage("drag"); Fl::e_x+=8; canvas->handle(FL_DRAG);
        require(document_->snapshot()==snapshot,"Nested guide changed document before release"); nested_stage("release"); canvas->handle(FL_RELEASE); nested_stage("layout after release"); wait();
        require(!find_table(*document_->snapshot(),nested).column_widths.empty() && find_table(*document_->snapshot(),id).column_widths==find_table(*snapshot,id).column_widths,"Nested drag changed ancestor columns or missed child");
        nested_stage("undo"); document_->undo(); wait(); require(find_table(*document_->snapshot(),nested).column_widths.empty(),"Nested drag did not Undo atomically");
    }
    nested_stage("remove fixture"); document_->undo(); wait(); active_->select(selected);
    active_->editable(false); before=document_->snapshot(); bool rejected=false;
    try { active_->set_table_column_widths(id,{3000,3000}); } catch(const std::logic_error&) { rejected=true; }
    active_->editable(true); require(rejected && document_->snapshot()==before,"Read-only width command edited the document");
    nested_stage("restore viewport"); active_->zoom(original_zoom); active_->scroll_to(original_x,original_y); wait(); nested_stage("complete");
#else
    (void)capture;
#endif
}
