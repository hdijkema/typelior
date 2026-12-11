// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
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
// Qualify imported repeating headers with physical pointer/key input in two
// windows. No system input, clipboard, application preferences or user files.
int main(int argc,char** argv) {
    try {
        require(argc==2,"Supply explicit pinned font");typelior_test::NativeEvents boundary;
        std::ifstream input(argv[1],std::ios::binary);FontFace face(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(input),{}});
        auto d=std::make_shared<Document>();
        d->edit("Header source",[](Edit& edit) {
            edit.insert({1,0},"Body text");const auto header=edit.ensure_header(240);
            const auto p=find_story(edit.state(),header).blocks.front().id;edit.insert({p,0},"Header one.\nHeader two.");
            std::vector<std::uint8_t> pixels(16,255);pixels[0]=0;FrameGeometry size;size.width=300;size.height=240;
            edit.insert_image({p,23},size,2,2,pixels);
        });
        d=std::make_shared<Document>(import_docx(export_docx(d->snapshot()).bytes).checkpoint);
        const auto header=d->snapshot()->header,text=find_story(*d->snapshot(),header).blocks.front().id;
        const auto original=find_paragraph(*d->snapshot(),text).text;
        auto session=std::make_shared<LayoutSession>(d,std::vector<FontBinding>{{"Liberation Serif",false,false,{face}}});
        Fl_Double_Window window(650,700,"Owned header input proof");auto* left=new Fl_Paged_Writer_View(0,0,650,700,session);window.end();
        Fl_Double_Window other(650,700,"Independent shared header view");auto* right=new Fl_Paged_Writer_View(0,0,650,700,session);other.end();
        window.show();other.show();ready(*left,*right);left->focus_editor();auto* canvas=left->child(0);
        for(double zoom:{.8,1.,1.25}) {
            left->zoom(zoom);Fl::check();const auto [x,y]=point(*left,text,0);mouse(*canvas,FL_PUSH,x,y);mouse(*canvas,FL_RELEASE,x,y);
            require(left->selected_paragraph()==text && left->selection().last.position.byte_offset==0,"Physical header hit selected body");
        }
        typelior_test::NativeEvents::key(*canvas,FL_Down);require(left->selected_paragraph()==text && left->selection().last.position.byte_offset>=12,"Down escaped header");
        typelior_test::NativeEvents::key(*canvas,FL_End,FL_CTRL);require(left->selected_paragraph()==text && left->selection().last.position.byte_offset==26,"Ctrl+End escaped header");
        typelior_test::NativeEvents::key(*canvas,'a',FL_CTRL);require(left->editor().selected_text()==original,"Ctrl+A included main text");
        left->insert_text("Replacement");ready(*left,*right);require(d->snapshot()->objects.empty() && right->layout()->document==d->snapshot(),"Shared replacement left an image orphan or stale view");
        d->undo();ready(*left,*right);require(d->snapshot()->objects.size()==1 && find_paragraph(*d->snapshot(),text).text==original,"Undo lost header/image");
        left->select({{{text,23}},{{text,23}}});typelior_test::NativeEvents::key(*canvas,FL_Delete);ready(*left,*right);require(d->snapshot()->objects.empty(),"Delete did not remove inline image");
        d->undo();ready(*left,*right);left->select({{{text,5}},{{text,5}}});typelior_test::NativeEvents::key(*canvas,FL_Enter);ready(*left,*right);
        require(find_story(*d->snapshot(),header).blocks.size()==2,"Enter did not split header locally");d->undo();ready(*left,*right);
        right->select({{{text,0}},{{text,0}}});right->insert_text("Shared ");ready(*left,*right);
        const auto reopened=import_docx(export_docx(d->snapshot()).bytes).checkpoint.state;
        require(reopened->header!=body_story && reopened->objects.size()==1 && find_paragraph(*reopened,find_story(*reopened,reopened->header).blocks.front().id).text.starts_with("Shared "),"Edited header failed strict save/reopen");
        require(find_paragraph(*d->snapshot(),1).text=="Body text","Header input changed body text");
        // Distinct first-header frames participate in ordinary physical input,
        // independent source selection, shared layout and strict save/reopen.
        ObjectId frame=0;ParagraphId frame_text=0;
        d->edit("First page frame",[&](Edit& edit) {
            const auto first=edit.ensure_header(240,true),anchor_text=find_story(edit.state(),first).blocks.front().id;
            const auto anchor=edit.add_bookmark("NativeFrame",{{{anchor_text,0}},{{anchor_text,0}}});FrameGeometry box;box.x=2000;box.y=1500;box.width=2500;box.height=1400;box.relative_to_page=true;
            frame=edit.add_anchored_object(AnchoredKind::text_box,anchor,box);frame_text=find_story(edit.state(),find_object(edit.state(),frame).content).blocks.front().id;edit.insert({frame_text,0},"Frame text");
        });ready(*left,*right);
        for(double zoom:{.8,1.,1.25}) {
            // Use an interior glyph so pixel rounding stays inside the frame.
            left->zoom(zoom);Fl::check();const auto [x,y]=point(*left,frame_text,1);
            mouse(*canvas,FL_PUSH,x,y);mouse(*canvas,FL_RELEASE,x,y);
            require(left->selected_paragraph()==frame_text,"Page-frame hit selected body/header root");
        }
        typelior_test::NativeEvents::key(*canvas,'a',FL_CTRL);require(left->editor().selected_text()=="Frame text","Frame Ctrl+A escaped its story");
        left->insert_text("Changed frame");ready(*left,*right);require(find_paragraph(*right->layout()->document,frame_text).text=="Changed frame","Frame edit did not reach second view");
        d->undo();ready(*left,*right);require(find_paragraph(*d->snapshot(),frame_text).text=="Frame text","Frame Undo lost source content");
        const auto frames=import_docx(export_docx(d->snapshot()).bytes).checkpoint.state;
        require(frames->different_first_header && std::any_of(frames->paragraphs.begin(),frames->paragraphs.end(),[](const auto& p) {return p->text=="Frame text";}),"First-page frame failed DOCX save/reopen");
        // A footer remains an independent native editing scope in shared views.
        auto checkpoint=d->checkpoint();auto state=std::make_shared<DocumentState>(*checkpoint.state);
        const auto footer=checkpoint.next_id++;auto footer_text=checkpoint.next_id++;
        state->stories.push_back({footer,StoryKind::footer,footer,{{BlockKind::paragraph,footer_text}}});
        state->paragraphs.push_back(std::make_shared<const Paragraph>(Paragraph{footer_text,"Footer source"}));
        SectionProperties section;section.page=state->page;section.footer=section.first_footer=footer;section.different_first_page=state->different_first_header;state->final_section=section;checkpoint.state=state;
        Document footer_fixture(checkpoint);const auto imported_footer=import_docx(export_docx(footer_fixture.snapshot()).bytes,{false,d->checkpoint().next_id}).checkpoint;
        footer_text=find_story(*imported_footer.state,imported_footer.state->final_section->footer).blocks.front().id;
        d->edit("Install footer fixture",[&](Edit& edit) {edit.replace_document(imported_footer);});ready(*left,*right);
        for(double zoom:{.8,1.,1.25}) {
            // Start outside the footer and scroll its retained point into the
            // canvas. Off-screen coordinates cannot qualify native hit testing.
            const auto body=find_story(*d->snapshot(),body_story).blocks.front().id;
            left->select({{{body,0}},{{body,0}}});left->refresh();left->zoom(zoom);Fl::check();
            const auto before=point(*left,footer_text,1);
            // scroll_to updates geometry synchronously; do not interleave the
            // old body's deferred caret-reveal timer with this pointer event.
            left->scroll_to(left->scroll_x(),left->scroll_y()+before.second-canvas->y()-canvas->h()/2);
            const auto [x,y]=point(*left,footer_text,1);
            require(x>=canvas->x() && x<canvas->x()+canvas->w() && y>=canvas->y() && y<canvas->y()+canvas->h(),"Footer test point is outside the visible canvas");
            mouse(*canvas,FL_PUSH,x,y);mouse(*canvas,FL_RELEASE,x,y);
            require(left->selected_paragraph()==footer_text && left->selection().last.position.byte_offset==1,"Footer physical hit selected body or wrong offset");
        }
        typelior_test::NativeEvents::key(*canvas,'a',FL_CTRL);require(left->editor().selected_text()=="Footer source","Footer Ctrl+A escaped its story");
        left->insert_text("Changed footer");ready(*left,*right);require(find_paragraph(*right->layout()->document,footer_text).text=="Changed footer","Shared footer update was stale");
        d->undo();ready(*left,*right);require(find_paragraph(*d->snapshot(),footer_text).text=="Footer source","Footer Undo lost source");
        const auto saved_footer=import_docx(export_docx(d->snapshot()).bytes).checkpoint.state;
        require(saved_footer->final_section && find_story(*saved_footer,saved_footer->final_section->footer).kind==StoryKind::footer,"Footer disappeared on save/reopen");
        window.hide();other.hide();std::cout<<"PASS native header pointer/key/zoom, inline-image deletion, Undo and two shared views\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
