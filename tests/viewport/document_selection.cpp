// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/fl_draw.H>
#include <fstream>
#include <iostream>
#include <iterator>
#include "../ui/native_events.h"
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
// Test-owned input and font only; no native clipboard, recovery or user documents.
void ready(fltk_writer::Fl_Paged_Writer_View& view) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!view.session()->result() && view.session()->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.005);
    Fl::check(); view.refresh(); Fl::flush();
    require(view.layout()!=nullptr,"Selection fixture has no current layout");
}
}
int main(int argc,char** argv) {
    try {
        require(argc==2,"Supply explicit font");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        auto document=std::make_shared<Document>(); ObjectId table=0; ParagraphId cell_paragraph=0;
        document->edit("Mixed document",[&](Edit& edit) {
            edit.insert({1,0},"Before"); table=edit.insert_table(body_story,1,1,2);
            const auto owners=find_table(edit.state(),table).cells;
            cell_paragraph=find_story(edit.state(),owners[0]).blocks.front().id;
            edit.insert({cell_paragraph,0},"Cell one");
            edit.insert({find_story(edit.state(),owners[1]).blocks.front().id,0},"Cell two");
            edit.append_paragraph("After");
        });
        auto session=std::make_shared<LayoutSession>(document,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
        Fl_Double_Window window(850,700,"Whole document selection regression");
        auto* view=new fltk_writer::Fl_Paged_Writer_View(0,0,850,700,session);
        view->selection_color(fl_rgb_color(0,102,204));
        window.end(); window.show(); view->focus_editor(); ready(*view);
        const auto source=document->snapshot();
        view->select_all();
        require(view->editor().selected_text()=="Before\nCell one\tCell two\nAfter","Select All omitted table content");
        require(view->editor().selected_paragraphs().size()==4 && document->snapshot()==source,"Select All changed content or skipped paragraphs");
        Fl::flush();
        std::unique_ptr<Fl_RGB_Image> painted(fl_capture_window(&window,0,0,window.w(),window.h()));
        require(painted!=nullptr,"Cannot capture selected native document");
        unsigned char r,g,b; Fl::get_color(view->selection_color(),r,g,b);
        std::size_t selected_pixels=0;
        const auto stride=painted->ld() ? painted->ld() : painted->data_w()*painted->d();
        for(int y=0;y<painted->data_h();++y) for(int x=0;x<painted->data_w();++x) {
            const auto* pixel=reinterpret_cast<const unsigned char*>(painted->data()[0])+y*stride+x*painted->d();
            selected_pixels+=pixel[0]==r && pixel[1]==g && pixel[2]==b;
        }
        if(selected_pixels<=2000) throw std::runtime_error("Mixed selection palette pixels: "+std::to_string(selected_pixels));
        view->editable(false); view->select_all();
        bool readonly=false; try { view->insert_text("forbidden"); } catch(const std::logic_error&) { readonly=true; }
        require(readonly && document->snapshot()==source,"Readonly mixed selection accepted replacement"); view->editable(true);
        // The native shortcut must select the document from a cell as well.
        view->select({{{cell_paragraph,0}},{{cell_paragraph,0}}});
        typelior_test::NativeEvents events; events.key(*view->child(0), 'a', FL_CTRL);
        require(view->editor().selected_text()=="Before\nCell one\tCell two\nAfter","Ctrl+A from a cell did not select the document");
        view->insert_text("Replacement"); ready(*view);
        require(document->snapshot()->tables.empty() && document->snapshot()->paragraphs.size()==1 && document->snapshot()->paragraphs.front()->text=="Replacement","Replacing the document left selected structure behind");
        document->undo(); ready(*view);
        require(document->snapshot()->tables.size()==1 && find_table(*document->snapshot(),table).columns==2,"Undo lost selected table content");
        // A real mouse drag crosses a table, an ordinary paragraph and another table.
        document->edit("Second table",[&](Edit& edit) {
            edit.append_paragraph("Between tables");
            const auto t=edit.insert_table(body_story,4,1,1);
            edit.insert({find_story(edit.state(),find_table(edit.state(),t).cells.front()).blocks.front().id,0},"Second table");
            edit.append_paragraph("Tail");
        });
        ready(*view); const auto layout=view->layout();
        const auto& first_cell=layout->pages[0].cells.front(); const auto& last_cell=layout->pages[0].cells.back();
        const auto page=view->page_rectangle(0); const auto scale=view->zoom()/15.;
        auto mouse=[&](int event,const LayoutCell& cell) {
            const auto x=Fl::e_x,y=Fl::e_y,key=Fl::e_keysym,state=Fl::e_state;
            Fl::e_x=static_cast<int>(page.x+(cell.left+cell.width/2)*scale);
            Fl::e_y=static_cast<int>(page.y+(cell.top+cell.height/2)*scale);
            Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1;
            view->child(0)->handle(event);
            Fl::e_x=x; Fl::e_y=y; Fl::e_keysym=key; Fl::e_state=state;
        };
        mouse(FL_PUSH,first_cell); mouse(FL_DRAG,last_cell); mouse(FL_RELEASE,last_cell);
        require(view->editor().block_selection() && view->editor().selected_text().find("Between tables")!=std::string::npos && view->editor().selected_text().find("Second table")!=std::string::npos,"Physical drag did not select tables and the intervening paragraph");
        require(!selection_boxes(*layout,*view->editor().block_selection()).empty(),"Mixed selection has no visible geometry");
        window.hide(); std::cout<<"PASS whole-document selection, native Ctrl+A, table text and atomic replacement/Undo\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
