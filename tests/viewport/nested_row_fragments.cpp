// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include "../ui/native_events.h"
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
using namespace turjan;
using namespace fltk_writer;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
void ready(LayoutSession& session) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!session.result() && session.error().empty() && std::chrono::steady_clock::now()<end) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    require(bool(session.result()),"Row fragment layout did not publish");
}
}
// Real test-owned views share one source. No OS clipboard, user data or app windows.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and capture directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    auto d=std::make_shared<Document>(); ObjectId id=0,inner=0; ParagraphId paragraph=0,header=0;
    d->edit("Nested tall child editor fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,1,2,2); const auto cells=find_table(e.state(),id).cells;
        e.set_table_header_rows(id,1); e.set_table_row_height(id,0,{RowHeightRule::exact,600}); e.set_table_row_height(id,1,{RowHeightRule::automatic,0,true});
        e.insert({find_story(e.state(),cells[0]).blocks.front().id,0},"OuterHeader");
        e.insert({find_story(e.state(),cells[2]).blocks.front().id,0},"Before caf\xc3\xa9");
        inner=e.insert_table(cells[2],1,3,2); const auto child=find_table(e.state(),inner).cells; e.set_table_header_rows(inner,1);
        for(std::size_t row=0;row<3;++row) {
            e.set_table_row_height(inner,row,row==1 ? TableRowHeight{RowHeightRule::automatic,0,true} : TableRowHeight{RowHeightRule::exact,600});
            for(std::size_t col=0;col<2;++col) e.insert({find_story(e.state(),child[row*2+col]).blocks.front().id,0},(row<2 ? "InnerH" : "Data")+std::to_string(row)+"C"+std::to_string(col));
        }
        paragraph=find_story(e.state(),child[2]).blocks.front().id;
        std::string text; for(int n=0;n<60;++n) { if(n) text+="\n"; text+="Long"+std::to_string(100+n)+" caf\xc3\xa9"; }
        e.erase(paragraph,0,find_paragraph(e.state(),paragraph).text.size()); e.insert({paragraph,0},text); header=find_story(e.state(),child[0]).blocks.front().id;
        e.append_paragraph(cells[2],"AfterNested");
    });
    auto session=std::make_shared<LayoutSession>(d,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}}); ready(*session);
    typelior_test::NativeEvents events;
    Fl_Double_Window window(940,320,"Nested tall row editing test");
    auto* first=new Fl_Paged_Writer_View(10,10,450,300,session); auto* second=new Fl_Paged_Writer_View(480,10,450,300,session); window.end(); window.show();
    first->zoom(.8); second->zoom(.8); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); } Fl::check();
    require(first->layout()->pages.size()>=3,"Native row fixture lacks continuation pages");
    std::size_t continued_page=0;
    for(std::size_t page=1;page<first->layout()->pages.size();++page) {
        const auto& lines=first->layout()->pages[page].lines;
        const auto first_line=std::find_if(lines.begin(),lines.end(),[&](const auto& item) { return item.paragraph==paragraph && !item.runs.empty(); });
        if(first_line!=lines.end() && first_line->first>0) { continued_page=page; break; }
    }
    require(continued_page>0,"Nested child has no continued source occurrence");
    const auto initial_scale=first->zoom()/15.; const auto initial_page=first->page_rectangle(continued_page);
    first->scroll_to(0,initial_page.y-first->y()-20); Fl::check();
    const auto current=first->page_rectangle(continued_page); const LineBox* line=nullptr;
    for(const auto& item:first->layout()->pages[continued_page].lines) if(item.paragraph==paragraph && !item.runs.empty()) { line=&item; break; }
    require(line && line->first>0,"Continuation source line missing");
    const auto offset=line->first; const auto original=find_paragraph(*d->snapshot(),paragraph).text;
    require(original.find("Long100")==0,"Nested fixture source changed");
    auto* canvas=first->child(0); const int old_x=Fl::e_x,old_y=Fl::e_y,old_key=Fl::e_keysym,old_state=Fl::e_state;
    const auto point=line_point(*line,line->carets[0].x,line->top+line->height/2);
    Fl::e_x=static_cast<int>(current.x+point.x*initial_scale); Fl::e_y=static_cast<int>(current.y+point.y*initial_scale); Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1;
    canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
    require(first->selection().last.position.paragraph==paragraph && first->selection().last.position.byte_offset==offset,"Native row fragment click missed source start");
    for(int cycle=0;cycle<6;++cycle) {
        first->insert_text("X"); ready(*session); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); } Fl::check();
        auto expected=original; expected.insert(offset,"X"); require(find_paragraph(*d->snapshot(),paragraph).text==expected,"Fragment edit changed the wrong source bytes");
        require(first->scroll_y()>150,"Editing a row fragment jumped to its primary page");
        require(second->layout()->document==d->snapshot(),"Second view retained stale row fragments");
        std::size_t lines=0; for(const auto& geometry:second->layout()->pages) for(const auto& item:geometry.lines) if(item.paragraph==paragraph && !item.runs.empty()) ++lines;
        require(lines>=60,"Editing duplicated or lost canonical row lines");
        d->undo(); ready(*session); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); } Fl::check();
        require(find_paragraph(*d->snapshot(),paragraph).text==original && first->scroll_y()>150,"Undo lost header source or visual occurrence");
    }
    // A child separator on a continued outer row edits only that child table.
    for(double zoom:{.75,1.,1.5}) {
        first->zoom(zoom); first->refresh(); const auto rect=first->page_rectangle(continued_page); first->scroll_to(0,first->scroll_y()+rect.y-first->y()-20); Fl::check();
        const auto geometry=first->layout(); const auto& cells=geometry->pages[continued_page].cells;
        const auto box=std::find_if(cells.begin(),cells.end(),[&](const auto& cell) { return cell.table==inner && cell.row==1 && cell.column==0; });
        require(box!=cells.end(),"Nested continued separator missing"); const auto page=first->page_rectangle(continued_page); const auto scale=first->zoom()/15.; const auto snapshot=d->snapshot();
        Fl::e_x=static_cast<int>(std::round(page.x+(box->left+box->width)*scale)); Fl::e_y=std::min(canvas->y()+canvas->h()-12,static_cast<int>(std::round(page.y+(box->top+box->height/2)*scale)));
        require(Fl::e_y>page.y+box->top*scale && Fl::e_y<page.y+(box->top+box->height)*scale,"Nested separator fixture point is outside its visible fragment");
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_x+=8; canvas->handle(FL_DRAG);
        require(d->snapshot()==snapshot,"Nested continuation drag authored intermediate edits"); canvas->handle(FL_RELEASE); Fl::e_state=0; ready(*session); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); }
        if(find_table(*d->snapshot(),inner).column_widths.empty() || !find_table(*d->snapshot(),id).column_widths.empty()) std::cerr<<"zoom="<<zoom<<" xy="<<Fl::e_x<<","<<Fl::e_y<<" canvas="<<canvas->x()<<","<<canvas->y()<<","<<canvas->w()<<","<<canvas->h()<<" box="<<box->left<<","<<box->top<<","<<box->width<<","<<box->height<<"\n";
        require(!find_table(*d->snapshot(),inner).column_widths.empty() && find_table(*d->snapshot(),id).column_widths.empty(),"Nested continuation resize missed child or changed parent");
        d->undo(); ready(*session); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); } require(find_table(*d->snapshot(),inner).column_widths.empty(),"Nested continuation resize did not Undo atomically");
    }
    first->zoom(.8); first->refresh(); const auto header_page=first->page_rectangle(2); first->scroll_to(0,first->scroll_y()+header_page.y-first->y()-20); Fl::check();
    const auto visible=first->page_rectangle(2); line=nullptr;
    for(const auto& item:first->layout()->pages[2].lines) if(item.paragraph==header) { line=&item; break; }
    require(line && line->repeated,"Nested repeated header missing");
    Fl::e_x=static_cast<int>(visible.x+line->carets[0].x*first->zoom()/15.); Fl::e_y=static_cast<int>(visible.y+(line->top+line->height/2)*first->zoom()/15.);
    Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
    require(first->selection().last.position.paragraph==header,"Nested repeated header click missed source");
    for(int cycle=0;cycle<2;++cycle) {
        first->insert_text("X"); ready(*session); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); }
        require(find_paragraph(*d->snapshot(),header).text=="XInnerH0C0" && first->scroll_y()>300,"Nested header edit lost canonical source/visual occurrence");
        for(const auto& page:second->layout()->pages) for(const auto& item:page.lines) if(item.paragraph==header) require(item.last==std::string("XInnerH0C0").size(),"Shared view retained stale child header");
        d->undo(); ready(*session); first->refresh(); second->refresh();
        { const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
          while(std::chrono::steady_clock::now()<settled) Fl::wait(.005); }
    }
    first->editable(false); const auto before=d->snapshot(); bool readonly=false;
    try { first->insert_text("readonly"); } catch(const std::logic_error&) { readonly=true; }
    require(readonly && d->snapshot()==before,"Readonly row fragment edited source");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); Fl::flush();
    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h())); require(image && !fl_write_png((directory/"nested-tall-views.png").string().c_str(),image.get()),"Cannot capture row fragment views");
    Fl::e_x=old_x; Fl::e_y=old_y; Fl::e_keysym=old_key; Fl::e_state=old_state; window.hide();
    std::cout<<"PASS nested tall row source edit/Undo, three-scale child resizing, repeated header editing and two native views\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
