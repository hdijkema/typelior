// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <turjan/notes.h>
#include <turjan/docx.h>
#include "../ui/native_events.h"
#include <FL/Fl_Double_Window.H>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
using fltk_writer::Fl_Paged_Writer_View;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Settle only this fixture's shared immutable layout; no global clipboard/input.
void ready(Fl_Paged_Writer_View& a,Fl_Paged_Writer_View& b) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!a.session()->result() && a.session()->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.005);
    require(bool(a.session()->result()),"Native note layout failed");a.refresh();b.refresh();Fl::check();Fl::flush();
}
// Synchronous process-local payload, restored even if the widget rejects input.
void mouse(Fl_Widget& widget,int event,int x,int y,int modifiers=0,int button=1) {
    const auto ox=Fl::e_x,oy=Fl::e_y,state=Fl::e_state,key=Fl::e_keysym;
    auto restore=[&] {Fl::e_x=ox;Fl::e_y=oy;Fl::e_state=state;Fl::e_keysym=key;};
    Fl::e_x=x;Fl::e_y=y;Fl::e_state=modifiers;Fl::e_keysym=FL_Button+button;
    try {require(widget.handle(event)==1,"Native note mouse event unhandled");restore();}catch(...) {restore();throw;}
}
// Coordinates come from retained physical source geometry, including the space
// reserved by the generated body prefix. The test never guesses font pixel widths.
std::pair<int,int> point(Fl_Paged_Writer_View& view,ParagraphId id,std::size_t offset) {
    const auto layout=view.layout();
    for(std::size_t p=0;p<layout->pages.size();++p) for(const auto& line:layout->pages[p].lines) if(line.paragraph==id)
        for(const auto& stop:line.carets) if(stop.byte_offset==offset) {
            const auto page=view.page_rectangle(p);const auto factor=view.zoom()/15.;
            return {int(page.x+stop.x*factor+.5),int(page.y+(line.top+line.height/2)*factor+.5)};
        }
    throw std::runtime_error("Missing native note caret point");
}
}
int main(int argc,char** argv) {
    try {
        require(argc==2 || argc==3,"Supply explicit pinned font and optional footnote mode");
        const auto kind=argc==3 ? AnchoredKind::footnote : AnchoredKind::endnote;typelior_test::NativeEvents boundary;
        std::ifstream input(argv[1],std::ios::binary);FontFace face(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(input),{}});
        auto d=std::make_shared<Document>();ObjectId note=0;ParagraphId text=0;
        d->edit("Native notes",[&](Edit& e) {
            auto page=e.state().page;page.width=6000;page.height=7000;page.margin_left=page.margin_right=500;page.margin_top=page.margin_bottom=500;e.set_page(page);
            e.insert({1,0},"Body text");note=e.insert_note({1,4},kind);text=find_story(e.state(),find_object(e.state(),note).content).blocks.front().id;
            e.insert({text,0},"Note line one.\nNote line two.");
            const auto next=e.insert_note({1,0},kind);e.insert({find_story(e.state(),find_object(e.state(),next).content).blocks.front().id,0},"Other note.");
        });
        // Native input must operate on actual imported note graphs/marker styles,
        // not only graphs constructed directly through the in-memory Edit API.
        d=std::make_shared<Document>(import_docx(export_docx(d->snapshot()).bytes).checkpoint);
        text=0;
        for(const auto& object:d->snapshot()->objects) {
            const auto candidate=find_story(*d->snapshot(),object.content).blocks.front().id;
            if(find_paragraph(*d->snapshot(),candidate).text=="Note line one.\nNote line two.") {note=object.id;text=candidate;}
        }
        require(text!=0,"DOCX lost native note fixture");
        auto session=std::make_shared<LayoutSession>(d,std::vector<FontBinding>{{"Liberation Serif",false,false,{face}}});
        Fl_Double_Window window(560,600,"Owned endnote input proof");auto* left=new Fl_Paged_Writer_View(0,0,560,600,session);window.end();
        Fl_Double_Window other(560,600,"Second independent note view");auto* right=new Fl_Paged_Writer_View(0,0,560,600,session);other.end();
        window.show();other.show();ready(*left,*right);left->focus_editor();
        const auto reference=note_navigation_target(*d->snapshot(),{text,0});require(reference.has_value(),"Return target missing");
        const auto destination=note_navigation_target(*d->snapshot(),*reference);require(destination && destination->paragraph==text,"Note target missing");
        left->select({{*reference},{*reference}});left->select({{*destination},{*destination}});
        auto* canvas=left->child(0);const auto [x,y]=point(*left,text,0);
        mouse(*canvas,FL_PUSH,x,y);mouse(*canvas,FL_RELEASE,x,y);
        require(left->selected_paragraph()==text && left->selection().last.position.byte_offset==0,"Note prefix hit lost source offset zero");
        typelior_test::NativeEvents::key(*canvas,FL_Down);require(left->selected_paragraph()==text && left->selection().last.position.byte_offset>=15,"Down did not stay in note text");
        typelior_test::NativeEvents::key(*canvas,FL_End,FL_CTRL);require(left->selected_paragraph()==text && left->selection().last.position.byte_offset==29,"Ctrl+End escaped note story");
        typelior_test::NativeEvents::key(*canvas,FL_Down);require(left->selected_paragraph()==text,"Vertical note navigation entered body/another note");
        typelior_test::NativeEvents::key(*canvas,FL_Home,FL_CTRL);require(left->selection().last.position.byte_offset==0,"Ctrl+Home escaped note");
        typelior_test::NativeEvents::key(*canvas,'a',FL_CTRL);
        require(left->editor().selected_text()=="Note line one.\nNote line two.","Ctrl+A selected body or generated prefix");
        right->select({{{text,3}},{{text,3}}});left->insert_text("Edited note");ready(*left,*right);
        require(find_paragraph(*d->snapshot(),text).text=="Edited note" && find_paragraph(*d->snapshot(),1).text.find("Body")!=std::string::npos,"Native note edit changed main text");
        d->undo();ready(*left,*right);require(find_paragraph(*d->snapshot(),text).text=="Note line one.\nNote line two.","Shared note Undo failed");
        left->select({{{text,0}},{{text,0}}});const auto [bx,by]=point(*left,1,0);
        mouse(*canvas,FL_PUSH,x,y);mouse(*canvas,FL_DRAG,bx,by);mouse(*canvas,FL_RELEASE,bx,by);
        require(left->selected_paragraph()==text,"Drag crossed independent note story");
        mouse(*canvas,FL_PUSH,bx,by,FL_SHIFT);mouse(*canvas,FL_RELEASE,bx,by);
        require(left->selected_paragraph()==1 && left->selection().first.position.paragraph==1,"Shift-click made a cross-note range");
        int menus=0;left->context_menu([&](auto&,const auto& context) {require(context.at.paragraph==text,"Note context lost source identity");++menus;return true;});
        mouse(*canvas,FL_PUSH,x,y,0,3);require(menus==1,"Replaceable note context menu missing");
        d->edit("Remove reference",[&](Edit& e) {e.remove_anchored_object(note);});ready(*left,*right);
        require(right->selected_paragraph()==1,"Removing reference left another view in a deleted note");
        d->undo();ready(*left,*right);require(right->selected_paragraph()==text,"Undo did not restore independent note selection");
        require(left->layout()==right->layout(),"Two note views did not share the current layout");window.hide();other.hide();
        std::cout<<"PASS native note hits, local navigation/Ctrl+A, shared typing/history, context and cross-story pointer guards\n";
    }catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
