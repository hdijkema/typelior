// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "font_catalog.h"
#include "native_events.h"
#include <fltk_writer/paged_view.h>
#include <FL/Fl_Double_Window.H>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string_view>
using namespace turjan;
using fltk_writer::Fl_Paged_Writer_View;
namespace {
const char* phase="import";
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Settle just this test's shared revision, without preferences or system input.
void ready(Fl_Paged_Writer_View& a,Fl_Paged_Writer_View& b) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(20);
    while(!a.session()->result() && a.session()->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.005);
    require(bool(a.session()->result()),"Explicit document failed native layout");a.refresh();b.refresh();Fl::check();Fl::flush();
    require(a.layout()->document==a.session()->document()->snapshot() && b.layout()==a.layout(),"Shared native document revision was stale");
}
// Reveal source geometry and dispatch owned pointer events synchronously. The
// desktop mouse/keyboard/clipboard are never read, moved or modified.
void click(Fl_Paged_Writer_View& view,ParagraphId paragraph,std::optional<std::uint8_t> column={}) {
    const auto state=view.session()->document()->snapshot();const auto& text=find_paragraph(*state,paragraph).text;
    const auto body=find_story(*state,body_story).blocks.front().id;
    const auto previous=paragraph==body ? text.size() : 0;
    view.select({{{body,previous}},{{body,previous}}});view.refresh();Fl::check();
    const auto layout=view.layout();
    for(std::size_t p=0;p<layout->pages.size();++p) for(const auto& line:layout->pages[p].lines) if(line.paragraph==paragraph && (!column || line.text_column==*column) && !line.carets.empty() && visible_vertical_bounds(line).bottom>visible_vertical_bounds(line).top) {
        const auto factor=view.zoom()/15.;auto page=view.page_rectangle(p);auto* canvas=view.child(0);
        const auto visible=visible_vertical_bounds(line);
        const auto advance=line.carets.size()>1 ? line.carets[1].x-line.carets.front().x : 0.;
        const auto inside=line.carets.front().x+std::clamp(advance/4.,-30.,30.);
        auto x=int(page.x+inside*factor+.5),y=int(page.y+(visible.top+visible.bottom)/2*factor+.5);
        view.scroll_to(view.scroll_x()+x-canvas->x()-canvas->w()/2,view.scroll_y()+y-canvas->y()-canvas->h()/2);
        page=view.page_rectangle(p);x=int(page.x+inside*factor+.5);y=int(page.y+(visible.top+visible.bottom)/2*factor+.5);
        require(x>=canvas->x() && x<canvas->x()+canvas->w() && y>=canvas->y() && y<canvas->y()+canvas->h(),"Native document point is outside its canvas");
        const auto ox=Fl::e_x,oy=Fl::e_y,event_state=Fl::e_state,key=Fl::e_keysym;
        Fl::e_x=x;Fl::e_y=y;Fl::e_state=0;Fl::e_keysym=FL_Button+1;
        auto restore=[&] {Fl::e_x=ox;Fl::e_y=oy;Fl::e_state=event_state;Fl::e_keysym=key;};
        try {require(canvas->handle(FL_PUSH)==1 && canvas->handle(FL_RELEASE)==1,"Native document pointer event unhandled");restore();}catch(...) {restore();throw;}
        if(view.selected_paragraph()!=paragraph || view.selection().last.position.byte_offset!=line.carets.front().byte_offset)
            std::cerr<<"Pointer target="<<paragraph<<':'<<line.carets.front().byte_offset<<" actual="<<view.selected_paragraph()<<':'<<view.selection().last.position.byte_offset<<" xy="<<x<<','<<y<<'\n';
        require(view.selected_paragraph()==paragraph && view.selection().last.position.byte_offset==line.carets.front().byte_offset,"Native document hit selected a different story/offset");return;
    }
    throw std::runtime_error("Explicit document source has no visible native caret");
}
// Supply the complete local text-event payload, including compose state, even
// while the previous revision is still being laid out on the worker thread.
void type(Fl_Widget& widget,char value) {
    const auto number=Fl::e_number,key=Fl::e_keysym,original=Fl::e_original_keysym,state=Fl::e_state,length=Fl::e_length,composition=Fl::compose_state;
    auto* before=Fl::e_text;char text[]{value,0};
    auto restore=[&] {Fl::e_number=number;Fl::e_keysym=key;Fl::e_original_keysym=original;Fl::e_state=state;Fl::e_length=length;Fl::compose_state=composition;Fl::e_text=before;};
    Fl::e_number=FL_KEYDOWN;Fl::e_keysym=value;Fl::e_original_keysym=value;Fl::e_state=0;Fl::e_length=1;Fl::e_text=text;Fl::compose_state=0;
    try {require(widget.handle(FL_KEYDOWN)==1,"Native text input was unhandled");restore();}catch(...) {restore();throw;}
}
}
// Generic explicit-path native document probe. CTest supplies a synthetic book;
// a private read-only file can use the identical path without source-name logic.
int main(int argc,char** argv) {
    try {
        require(argc==2 || (argc==3 && std::string_view(argv[2])=="--all-stories"),"Supply an explicit read-only DOCX path and optional --all-stories");typelior_test::NativeEvents input;
        auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(argv[1])).checkpoint);const auto original=document->snapshot();
        typelior::FontCatalog fonts(true);fonts.ensure_document(original);
        auto session=std::make_shared<LayoutSession>(document,fonts.bindings());
        Fl_Double_Window first(650,700,"Owned document input proof");auto* left=new Fl_Paged_Writer_View(0,0,650,700,session);first.end();
        Fl_Double_Window second(650,700,"Owned shared document proof");auto* right=new Fl_Paged_Writer_View(0,0,650,700,session);second.end();
        first.show();second.show();ready(*left,*right);left->zoom(.8);right->zoom(.8);left->focus_editor();
        if(original->page.columns.count>1) {
            phase="column pointer/navigation";const auto layout=left->layout();
            const auto& lines=layout->pages.front().lines;
            const auto next=std::find_if(lines.begin(),lines.end(),[](const auto& line) {return line.text_column==1 && line.height>0;});
            require(next!=lines.end() && next!=lines.begin(),"Column input fixture has no right-column text");
            click(*left,next->paragraph,std::uint8_t{1});require(left->selected_paragraph()==next->paragraph,"Right-column pointer lost its source");
            auto expected=find_paragraph(*original,next->paragraph).text;expected.insert(next->carets.front().byte_offset,"x");
            type(*left->child(0),'x');ready(*left,*right);
            require(find_paragraph(*right->layout()->document,next->paragraph).text==expected,"Right-column shared edit used a different source offset");
            document->undo();ready(*left,*right);require(document->snapshot()->paragraphs==original->paragraphs,"Right-column edit Undo changed source");
            const auto previous=std::prev(next);const auto at=Position{previous->paragraph,previous->carets.front().byte_offset};
            left->select({{at},{at}});left->refresh();
            typelior_test::NativeEvents::key(*left->child(0),FL_Down);ready(*left,*right);
            require(left->selected_paragraph()==next->paragraph,"Down did not cross the column boundary in source order");
            typelior_test::NativeEvents::key(*left->child(0),FL_Up);ready(*left,*right);
            require(left->selected_paragraph()==previous->paragraph,"Up did not return across the column boundary");
        }
        ParagraphId body=0;
        for(const auto& block:find_story(*original,body_story).blocks) if(block.kind==BlockKind::paragraph && !find_paragraph(*original,block.id).text.empty()) {body=block.id;break;}
        phase="initial body hit";require(body!=0,"Explicit document has no editable body paragraph");click(*left,body);
        const auto before=find_paragraph(*original,body).text;
        phase="burst typing";for(int i=0;i<8;++i) type(*left->child(0),'x');ready(*left,*right);
        require(find_paragraph(*document->snapshot(),body).text=="xxxxxxxx"+before,"Burst typing lost characters while layout was pending");
        document->undo();ready(*left,*right);require(document->snapshot()->paragraphs==original->paragraphs,"Grouped typing Undo changed original source");
        phase="whole-document selection";click(*left,body);typelior_test::NativeEvents::key(*left->child(0),'a',FL_CTRL);
        // A one-paragraph document has no extra bytes to select. Verify actual
        // main-story boundaries instead of assuming multiple paragraphs exist.
        const auto& blocks=find_story(*original,body_story).blocks;
        if(std::any_of(blocks.begin(),blocks.end(),[](const auto& block) {return block.kind==BlockKind::table;})) {
            const auto selected=left->editor().block_selection();
            require(selected && selected->story==body_story && selected->first==0 && selected->last==blocks.size()-1,"Document Ctrl+A did not select all body blocks");
        } else {
            const auto selected=left->selection();const auto& last=find_paragraph(*original,blocks.back().id);
            require(selected.first.position.paragraph==blocks.front().id && selected.first.position.byte_offset==0 && selected.last.position.paragraph==last.id && selected.last.position.byte_offset==last.text.size(),"Document Ctrl+A did not select the complete main story");
        }
        phase="whole-document replacement/Undo";left->insert_text("Owned replacement");ready(*left,*right);document->undo();ready(*left,*right);
        require(document->snapshot()->paragraphs==original->paragraphs && document->snapshot()->objects.size()==original->objects.size(),"Whole-document replacement Undo lost source objects");
        std::vector<StoryId> checked;
        for(const auto& story:original->stories) {
            const auto kind=story.kind;
            if(kind!=StoryKind::header && kind!=StoryKind::footer && kind!=StoryKind::text_box && !(argc==3 && (kind==StoryKind::footnote || kind==StoryKind::endnote))) continue;
            if(argc==2 && std::any_of(checked.begin(),checked.end(),[&](auto id) {return find_story(*original,id).kind==kind;})) continue;
            ParagraphId target=0;
            for(const auto& page:left->layout()->pages) for(const auto& line:page.lines)
                if(!target && line.story==story.id && !find_paragraph(*document->snapshot(),line.paragraph).text.empty()) target=line.paragraph;
            if(!target) continue;checked.push_back(story.id);phase="secondary story hit/edit";click(*left,target);
            typelior_test::NativeEvents::key(*left->child(0),'a',FL_CTRL);left->insert_text("Owned story edit");ready(*left,*right);
            require(find_paragraph(*right->layout()->document,target).text=="Owned story edit","Shared secondary story edit was lost");
            document->undo();ready(*left,*right);require(document->snapshot()->paragraphs==original->paragraphs && document->snapshot()->fields.size()==original->fields.size(),"Secondary story Undo lost source or fields");
        }
        const auto saved=import_docx(export_docx(document->snapshot()).bytes).checkpoint.state;
        require(saved->paragraphs.size()==original->paragraphs.size() && saved->objects.size()==original->objects.size() && saved->fields.size()==original->fields.size(),"Native document save/reopen lost content");
        first.hide();second.hide();std::cout<<"PASS native burst typing, whole-document selection/replacement, "<<checked.size()<<" secondary stories, shared views, Undo and strict save/reopen\n";
    }catch(const std::exception& error) {std::cerr<<phase<<": "<<error.what()<<'\n';return 1;}
}
