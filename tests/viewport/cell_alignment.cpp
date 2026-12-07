// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include "../ui/native_events.h"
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
using namespace turjan;
using namespace fltk_writer;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
void ready(LayoutSession& session) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!session.result() && session.error().empty() && std::chrono::steady_clock::now()<end) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    require(bool(session.result()),"Aligned layout did not publish");
}
}
// Own both views/session and restore injected event fields; no OS/user state.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and capture directory"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    auto d=std::make_shared<Document>(); StoryId owner=0; ParagraphId paragraph=0;
    d->edit("Aligned native fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); const auto table=e.insert_table(body_story,0,1,2); e.set_table_row_height(table,0,{RowHeightRule::automatic,0,true});
        const auto long_text=find_story(e.state(),find_table(e.state(),table).cells[0]).blocks.front().id;
        std::string text; for(int n=0;n<40;++n) { if(n) text+="\n"; text+="Long"+std::to_string(n); } e.insert({long_text,0},text);
        owner=find_table(e.state(),table).cells[1]; paragraph=find_story(e.state(),owner).blocks.front().id; e.insert({paragraph,0},"Aligned caf\xc3\xa9");
    });
    auto session=std::make_shared<LayoutSession>(d,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}}); ready(*session);
    typelior_test::NativeEvents events;
    Fl_Double_Window window(940,320,"Aligned cell editing test"); auto* first=new Fl_Paged_Writer_View(10,10,450,300,session); auto* second=new Fl_Paged_Writer_View(480,10,450,300,session); window.end(); window.show(); first->zoom(.8); second->zoom(.8);
    const int old_x=Fl::e_x,old_y=Fl::e_y,old_key=Fl::e_keysym,old_state=Fl::e_state; auto* canvas=first->child(0);
    auto refresh=[&] { ready(*session); first->refresh(); second->refresh(); Fl::check();
        // Observe the deferred caret-reveal timer before asserting scroll state.
        const auto settled=std::chrono::steady_clock::now()+std::chrono::milliseconds(45);
        while(std::chrono::steady_clock::now()<settled) Fl::wait(.005);
        require(second->layout()->document==d->snapshot(),"Second aligned view retained stale source"); };
    auto click=[&](std::size_t page,bool blank) {
        const auto rect=first->page_rectangle(page); first->scroll_to(0,first->scroll_y()+rect.y-first->y()-20); Fl::check();
        const auto current=first->page_rectangle(page); const LineBox* line=nullptr;
        for(const auto& item:first->layout()->pages[page].lines) if(item.paragraph==paragraph && item.runs.empty()==blank) { line=&item; break; }
        require(line,"Aligned source occurrence missing"); const auto point=line_point(*line,line->carets[0].x,line->top+line->height/2);
        Fl::e_x=static_cast<int>(current.x+point.x*first->zoom()/15.); Fl::e_y=static_cast<int>(current.y+point.y*first->zoom()/15.);
        require(Fl::e_x>=canvas->x() && Fl::e_x<canvas->x()+canvas->w() && Fl::e_y>=canvas->y() && Fl::e_y<canvas->y()+canvas->h(),"Aligned click fixture offscreen");
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
        require(first->selection().last.position.paragraph==paragraph,"Aligned click chose another source owner");
    };
    for(auto align:{CellVerticalAlignment::center,CellVerticalAlignment::bottom}) {
        d->edit("Vertical alignment",[&](Edit& e) { e.set_cell_vertical_alignment(owner,align); }); refresh();
        require(first->layout()->pages.size()>1,"Aligned fixture did not continue"); click(0,false);
        const auto original=find_paragraph(*d->snapshot(),paragraph).text;
        for(int cycle=0;cycle<3;++cycle) {
            first->insert_text("X"); refresh(); require(find_paragraph(*d->snapshot(),paragraph).text=="X"+original,"Aligned edit used incorrect UTF-8 bytes");
            std::size_t copies=0; for(const auto& page:second->layout()->pages) for(const auto& line:page.lines) if(line.paragraph==paragraph && !line.runs.empty()) ++copies;
            require(copies==1,"Aligned edit repeated source ink"); d->undo(); refresh();
        }
        click(1,true); const auto at=first->selection().last.position.byte_offset; require(at==original.size(),"Aligned blank continuation caret is not the source endpoint");
        const auto blank_scroll=first->scroll_y();
        first->insert_text("Y"); refresh();
        std::cout<<"Blank alignment "<<static_cast<int>(align)<<": scroll "<<blank_scroll<<" -> "<<first->scroll_y()<<", endpoint "<<at<<", text size "<<find_paragraph(*d->snapshot(),paragraph).text.size()<<'\n';
        require(find_paragraph(*d->snapshot(),paragraph).text==original+"Y" && first->scroll_y()>150,"Blank aligned continuation lost endpoint/visual page"); d->undo(); refresh();
    }
    first->editable(false); const auto state=d->snapshot(); bool readonly=false; try { first->insert_text("readonly"); } catch(const std::logic_error&) { readonly=true; } require(readonly && d->snapshot()==state,"Readonly aligned view edited source");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); Fl::flush();
    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h())); require(image && !fl_write_png((directory/"cell-alignment-views.png").string().c_str(),image.get()),"Cannot capture aligned views");
    Fl::e_x=old_x; Fl::e_y=old_y; Fl::e_keysym=old_key; Fl::e_state=old_state; window.hide();
    std::cout<<"PASS center/bottom clicks, shared UTF-8 editing/Undo, continuation endpoint and readonly\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
