// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
#include "../ui/native_events.h"
using namespace turjan;
using namespace fltk_writer;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
void ready(LayoutSession& session) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!session.result() && session.error().empty() && std::chrono::steady_clock::now()<end) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    require(bool(session.result()),"Repeated header layout did not publish");
}
}
// Real test-owned views share one source. No OS clipboard, user data or app windows.
int main(int argc,char** argv) {
 try {
    typelior_test::NativeEvents events;
    require(argc==3,"Supply font and capture directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    auto d=std::make_shared<Document>(); ObjectId id=0; ParagraphId paragraph=0;
    d->edit("Repeated header editor fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,0,13,2); const auto cells=find_table(e.state(),id).cells;
        paragraph=find_story(e.state(),cells[0]).blocks.front().id;
        for(std::size_t row=0;row<13;++row) { e.set_table_row_height(id,row,{RowHeightRule::exact,600}); for(std::size_t c=0;c<2;++c) e.insert({find_story(e.state(),cells[row*2+c]).blocks.front().id,0},row<2 ? "Header" : "Data"); }
        e.set_table_header_rows(id,2);
    });
    auto session=std::make_shared<LayoutSession>(d,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}}); ready(*session);
    Fl_Double_Window window(940,320,"Repeated header editing test");
    auto* first=new Fl_Paged_Writer_View(10,10,450,300,session); auto* second=new Fl_Paged_Writer_View(480,10,450,300,session); window.end(); window.show();
    first->zoom(.8); second->zoom(.8); first->refresh(); second->refresh(); Fl::check();
    require(first->layout()->pages.size()==3,"Native header fixture lacks continuation pages");
    const auto scale=first->zoom()/15.; const auto page=first->page_rectangle(1);
    first->scroll_to(0,page.y-first->y()-20); Fl::check();
    const auto current=first->page_rectangle(1); const LineBox* line=nullptr;
    for(const auto& item:first->layout()->pages[1].lines) if(item.paragraph==paragraph) { line=&item; break; }
    require(line && line->repeated,"Continuation source line missing");
    auto* canvas=first->child(0); const int old_x=Fl::e_x,old_y=Fl::e_y,old_key=Fl::e_keysym,old_state=Fl::e_state;
    const auto point=line_point(*line,line->carets[0].x,line->top+line->height/2);
    Fl::e_x=static_cast<int>(current.x+point.x*scale); Fl::e_y=static_cast<int>(current.y+point.y*scale); Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1;
    canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
    if(first->selection().last.position.paragraph!=paragraph || first->selection().last.position.byte_offset!=0)
        throw std::runtime_error("Native repeated header click missed source start: offset="+std::to_string(first->selection().last.position.byte_offset)+
            " clicks="+std::to_string(Fl::event_clicks()));
    for(int cycle=0;cycle<6;++cycle) {
        first->insert_text("X"); ready(*session); first->refresh(); second->refresh(); Fl::check();
        require(find_paragraph(*d->snapshot(),paragraph).text=="XHeader","Repeated edit duplicated source mutation");
        require(first->scroll_y()>150,"Editing a repeated header jumped to its primary page");
        for(std::size_t p=0;p<3;++p) {
            bool seen=false; for(const auto& item:second->layout()->pages[p].lines) if(item.paragraph==paragraph) { require(item.last==7,"Second view retained stale repeated text"); seen=true; }
            require(seen,"Shared view lost a header occurrence");
        }
        d->undo(); ready(*session); first->refresh(); second->refresh(); Fl::check();
        require(find_paragraph(*d->snapshot(),paragraph).text=="Header" && first->scroll_y()>150,"Undo lost header source or visual occurrence");
    }
    first->editable(false); const auto before=d->snapshot(); bool readonly=false;
    try { first->insert_text("readonly"); } catch(const std::logic_error&) { readonly=true; }
    require(readonly && d->snapshot()==before,"Readonly repeated header edited source");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); Fl::flush();
    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h())); require(image && !fl_write_png((directory/"repeated-header-views.png").string().c_str(),image.get()),"Cannot capture repeated header views");
    Fl::e_x=old_x; Fl::e_y=old_y; Fl::e_keysym=old_key; Fl::e_state=old_state; window.hide();
    std::cout<<"PASS repeated header click/edit/Undo and stable visual occurrence in two native views\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
