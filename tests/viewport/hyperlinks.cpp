// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include "../ui/native_events.h"
#include <FL/Fl_Double_Window.H>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
using fltk_writer::Fl_Paged_Writer_View;
namespace {
void require(bool v,const char* message) {if(!v)throw std::runtime_error(message);}
// Synthetic complete mouse payload; restore FLTK globals even if a callback throws.
void mouse(Fl_Widget& canvas,int event,int x,int y,int modifiers=0,int button=1) {
    const int old_number=Fl::e_number,old_x=Fl::e_x,old_y=Fl::e_y,old_state=Fl::e_state,old_key=Fl::e_keysym;
    auto restore=[&] {Fl::e_number=old_number;Fl::e_x=old_x;Fl::e_y=old_y;Fl::e_state=old_state;Fl::e_keysym=old_key;};
    Fl::e_number=event;Fl::e_x=x;Fl::e_y=y;Fl::e_state=modifiers;Fl::e_keysym=FL_Button+button;
    try {canvas.handle(event);restore();}catch(...) {restore();throw;}
}
}
// Installed consumer: canonical hit -> host callback/context. No system URI,
// clipboard or physical mouse input is used; callbacks can be replaced freely.
int main(int argc,char** argv) {
    try {
        require(argc==2,"Supply pinned font");std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        auto document=std::make_shared<Document>();document->edit("Link input",[](Edit& e) {e.insert({1,0},"Mail here");e.set_hyperlink(1,0,4,"mailto:example@example.invalid");});
        auto session=std::make_shared<LayoutSession>(document,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
        typelior_test::NativeEvents events;Fl_Double_Window window(640,600,"Synthetic hyperlink input");
        auto* view=new Fl_Paged_Writer_View(0,0,640,600,session);window.end();window.show();
        const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        while(!session->result() && session->error().empty() && std::chrono::steady_clock::now()<end)Fl::wait(.005);
        require(bool(session->result()),"Link layout did not finish");view->refresh();Fl::flush();
        const auto state=document->snapshot();const auto layout=session->result();const auto& line=layout->pages[0].lines[0];
        const auto page=view->page_rectangle(0);const double scale=96./1440;
        const int x=static_cast<int>(page.x+(line.left+line.clusters[0].right-line.clusters[0].left)*scale);
        const int y=static_cast<int>(page.y+(line.top+line.height/2)*scale);
        auto* canvas=view->child(0);int activated=0,contextual=0;
        view->hyperlink_activation([&](auto&,const auto& link) {require(link.target=="mailto:example@example.invalid","Activated wrong target");++activated;});
        mouse(*canvas,FL_PUSH,x,y);mouse(*canvas,FL_RELEASE,x,y);require(!activated,"Plain click launched link callback");
        mouse(*canvas,FL_PUSH,x,y,FL_CTRL);require(activated==1,"Ctrl click did not activate link");
        view->editable(false);mouse(*canvas,FL_PUSH,x,y,FL_CTRL);require(activated==2,"Readonly link activation failed");
        view->context_menu([&](auto&,const auto& context) {require(context.state==state && context.at.paragraph==1 && context.x==x && context.y==y,"Context lost canonical source/coordinates");++contextual;return true;});
        mouse(*canvas,FL_PUSH,x,y,0,3);require(contextual==1,"Generic body context menu was not called");
        view->context_menu([&](auto& source,const auto&) {++contextual;source.context_menu({});return true;});
        mouse(*canvas,FL_PUSH,x,y,0,3);mouse(*canvas,FL_PUSH,x,y,0,3);require(contextual==2,"Replacing/removing context callback failed");
        view->hyperlink_activation({});mouse(*canvas,FL_PUSH,x,y,FL_CTRL);mouse(*canvas,FL_RELEASE,x,y);require(activated==2,"Disabled link callback still ran");
        require(document->snapshot()==state && session->result()==layout,"Browsing links changed document/layout");window.hide();
        std::cout<<"PASS installed hyperlink input: plain/Ctrl click, readonly, replaceable content context and source invariance\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
