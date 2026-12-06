// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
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
#include <numeric>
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
    auto d=std::make_shared<Document>(); ObjectId id=0; StoryId merged=0; ParagraphId paragraph=0,header=0;
    d->edit("Spanning continuation editor fixture",[&](Edit& e) {
        e.set_page({7200,4200,300,300,300,300}); id=e.insert_table(body_story,1,10,2);
        e.set_table_header_rows(id,1); e.set_table_row_height(id,0,{RowHeightRule::exact,600});
        header=find_story(e.state(),table_cell_at(find_table(e.state(),id),0,0)).blocks.front().id; e.insert({header,0},"SpanHeader");
        merged=e.merge_table_cells(id,{1,0,8,1}); paragraph=find_story(e.state(),merged).blocks.front().id;
        std::string text; for(int n=0;n<17;++n) { if(n) text+="\n"; text+="Span"+std::to_string(n)+" caf\xc3\xa9"; } e.insert({paragraph,0},text);
        for(std::size_t row=1;row<=8;++row) {
            e.set_table_row_height(id,row,{RowHeightRule::minimum,720,true});
            e.insert({find_story(e.state(),table_cell_at(find_table(e.state(),id),row,1)).blocks.front().id,0},"Row"+std::to_string(row));
        }
    });
    auto session=std::make_shared<LayoutSession>(d,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}}); ready(*session);
    Fl_Double_Window window(940,320,"Spanning continuation editing test");
    auto* first=new Fl_Paged_Writer_View(10,10,450,300,session); auto* second=new Fl_Paged_Writer_View(480,10,450,300,session); window.end(); window.show();
    first->zoom(.8); second->zoom(.8); first->refresh(); second->refresh(); Fl::check();
    require(first->layout()->pages.size()>=3,"Native row fixture lacks continuation pages");
    const auto initial_scale=first->zoom()/15.; const auto initial_page=first->page_rectangle(1);
    first->scroll_to(0,initial_page.y-first->y()-20); Fl::check();
    const auto current=first->page_rectangle(1); const LineBox* line=nullptr;
    for(const auto& item:first->layout()->pages[1].lines) if(item.paragraph==paragraph && !item.runs.empty()) { line=&item; break; }
    require(line && line->first>0,"Continuation source line missing");
    const auto offset=line->first; const auto original=find_paragraph(*d->snapshot(),paragraph).text;
    require(original.find("\xc3\xa9")!=std::string::npos,"Span fixture lost UTF-8 bytes");
    auto* canvas=first->child(0); const int old_x=Fl::e_x,old_y=Fl::e_y,old_key=Fl::e_keysym,old_state=Fl::e_state;
    const auto point=line_point(*line,line->carets[0].x,line->top+line->height/2);
    Fl::e_x=static_cast<int>(current.x+point.x*initial_scale); Fl::e_y=static_cast<int>(current.y+point.y*initial_scale); Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1;
    canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
    require(first->selection().last.position.paragraph==paragraph && first->selection().last.position.byte_offset==offset,"Native row fragment click missed source start");
    for(int cycle=0;cycle<6;++cycle) {
        first->insert_text("X"); ready(*session); first->refresh(); second->refresh(); Fl::check();
        auto expected=original; expected.insert(offset,"X"); require(find_paragraph(*d->snapshot(),paragraph).text==expected,"Fragment edit changed the wrong source bytes");
        require(first->scroll_y()>150,"Editing a row fragment jumped to its primary page");
        require(second->layout()->document==d->snapshot(),"Second view retained stale row fragments");
        std::size_t lines=0; for(const auto& geometry:second->layout()->pages) for(const auto& item:geometry.lines) if(item.paragraph==paragraph && !item.runs.empty()) ++lines;
        require(lines==17,"Editing duplicated or lost canonical row lines");
        d->undo(); ready(*session); first->refresh(); second->refresh(); Fl::check();
        require(find_paragraph(*d->snapshot(),paragraph).text==original && first->scroll_y()>150,"Undo lost header source or visual occurrence");
    }
    // A separator on a continued spanning owner retains the whole table extent.
    for(double zoom:{.75,1.,1.5}) for(bool bottom:{false,true}) {
        if(bottom && zoom!=.75) continue;
        first->zoom(zoom); first->refresh(); const auto rect=first->page_rectangle(1); first->scroll_to(0,first->scroll_y()+rect.y-first->y()-20); Fl::check();
        const auto geometry=first->layout(); const auto& cells=geometry->pages[1].cells;
        const auto box=std::find_if(cells.begin(),cells.end(),[&](const auto& cell) { return cell.story==merged; });
        require(box!=cells.end(),"Span continued separator missing"); const auto page=first->page_rectangle(1); const auto scale=first->zoom()/15.; const auto snapshot=d->snapshot();
        Fl::e_x=static_cast<int>(std::round(page.x+(box->left+box->width)*scale)); Fl::e_y=static_cast<int>(std::round(page.y+(box->top+(bottom ? box->height : box->height/2))*scale));
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_x+=8; canvas->handle(FL_DRAG);
        require(d->snapshot()==snapshot,"Span continuation drag authored intermediate edits"); canvas->handle(FL_RELEASE); Fl::e_state=0; ready(*session); first->refresh(); second->refresh();
        require(!find_table(*d->snapshot(),id).column_widths.empty(),"Span continuation resize missed child or changed parent");
        const auto widths=find_table(*d->snapshot(),id).column_widths; require(std::accumulate(widths.begin(),widths.end(),Twips{0})==6600,"Span separator used its off-page owner row extent");
        d->undo(); ready(*session); first->refresh(); second->refresh(); require(find_table(*d->snapshot(),id).column_widths.empty(),"Span continuation resize did not Undo atomically");
    }
    // Physical span-tail height must not be written into an authored row by a
    // row-edge drag. Numeric source properties remain available to the host.
    const auto geometry=first->layout(); const auto& flowed=geometry->pages[1].rows[1]; const auto protected_page=first->page_rectangle(1); const auto snapshot=d->snapshot();
    require(flowed.source_height>0,"Span page lost source height marker");
    Fl::e_x=static_cast<int>(std::round(protected_page.x+(flowed.left+flowed.width*.52)*first->zoom()/15.));
    Fl::e_y=static_cast<int>(std::round(protected_page.y+(flowed.top+flowed.height)*first->zoom()/15.));
    require(Fl::e_x>=canvas->x() && Fl::e_x<canvas->x()+canvas->w() && Fl::e_y>=canvas->y() && Fl::e_y<canvas->y()+canvas->h(),"Protected row-edge fixture is offscreen");
    Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_y+=8; canvas->handle(FL_DRAG); canvas->handle(FL_RELEASE); Fl::e_state=0;
    require(d->snapshot()==snapshot,"Flowed span row-edge drag changed authored heights");
    first->zoom(.8); first->refresh(); const auto header_page=first->page_rectangle(2); first->scroll_to(0,first->scroll_y()+header_page.y-first->y()-20); Fl::check();
    const auto visible=first->page_rectangle(2); line=nullptr;
    for(const auto& item:first->layout()->pages[2].lines) if(item.paragraph==header) { line=&item; break; }
    require(line && line->repeated,"Span repeated header missing");
    Fl::e_x=static_cast<int>(visible.x+line->carets[0].x*first->zoom()/15.); Fl::e_y=static_cast<int>(visible.y+(line->top+line->height/2)*first->zoom()/15.);
    Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
    require(first->selection().last.position.paragraph==header,"Span repeated header click missed source");
    for(int cycle=0;cycle<2;++cycle) {
        first->insert_text("X"); ready(*session); first->refresh(); second->refresh();
        require(find_paragraph(*d->snapshot(),header).text=="XSpanHeader" && first->scroll_y()>300,"Span header edit lost canonical source/visual occurrence");
        for(const auto& page:second->layout()->pages) for(const auto& item:page.lines) if(item.paragraph==header) require(item.last==std::string("XSpanHeader").size(),"Shared view retained stale child header");
        d->undo(); ready(*session); first->refresh(); second->refresh();
    }
    // A single logical peer row now exceeds several pages inside the span.
    // Click its continued ink, edit source once, and observe both views and Undo.
    const auto tall=find_story(*d->snapshot(),table_cell_at(find_table(*d->snapshot(),id),2,1)).blocks.front().id;
    d->edit("Tall row inside spanning group",[&](Edit& e) {
        std::string text; for(int n=0;n<50;++n) { if(n) text+="\n"; text+="TallPeer"+std::to_string(n)+" caf\xc3\xa9"; }
        e.insert({tall,0},text);
    }); ready(*session); first->refresh(); second->refresh();
    const auto tall_original=find_paragraph(*d->snapshot(),tall).text;
    std::size_t tall_page=0; const LineBox* tall_line=nullptr;
    for(std::size_t page=0;page<first->layout()->pages.size();++page) {
        const auto& tall_geometry=first->layout()->pages[page];
        bool continued=false; for(const auto& row:tall_geometry.rows) if(row.table==id && row.row==2 && row.continues_before) continued=true;
        if(!continued) continue;
        for(const auto& item:tall_geometry.lines) if(item.paragraph==tall && !item.runs.empty() && item.first>0) { tall_page=page; tall_line=&item; break; }
        if(tall_line) break;
    }
    require(tall_line,"Tall logical row has no editable continuation");
    const auto tall_offset=tall_line->first; const auto tall_point=line_point(*tall_line,tall_line->carets[0].x,tall_line->top+tall_line->height/2);
    const auto before_scroll=first->page_rectangle(tall_page); first->scroll_to(0,first->scroll_y()+before_scroll.y-first->y()-20); Fl::check();
    const auto tall_rect=first->page_rectangle(tall_page);
    Fl::e_x=static_cast<int>(tall_rect.x+tall_point.x*first->zoom()/15.); Fl::e_y=static_cast<int>(tall_rect.y+tall_point.y*first->zoom()/15.);
    Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH); Fl::e_state=0; canvas->handle(FL_RELEASE);
    require(first->selection().last.position.paragraph==tall && first->selection().last.position.byte_offset==tall_offset,"Tall row click did not resolve canonical bytes");
    const auto tall_scroll=first->scroll_y();
    for(int cycle=0;cycle<3;++cycle) {
        first->insert_text("X"); ready(*session); first->refresh(); second->refresh(); Fl::check();
        auto expected=tall_original; expected.insert(tall_offset,"X");
        require(find_paragraph(*d->snapshot(),tall).text==expected && second->layout()->document==d->snapshot(),"Tall row edit lost source or second view publication");
        require(std::abs(first->scroll_y()-tall_scroll)<20,"Tall row edit left its clicked continuation viewport");
        d->undo(); ready(*session); first->refresh(); second->refresh();
        require(find_paragraph(*d->snapshot(),tall).text==tall_original,"Tall row Undo lost canonical UTF-8");
    }
    std::cout<<"Tall row source page "<<tall_page<<", scroll retained at "<<tall_scroll<<" logical pixels\n";
    first->editable(false); const auto before=d->snapshot(); bool readonly=false;
    try { first->insert_text("readonly"); } catch(const std::logic_error&) { readonly=true; }
    require(readonly && d->snapshot()==before,"Readonly row fragment edited source");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); Fl::flush();
    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h())); require(image && !fl_write_png((directory/"span-flow-views.png").string().c_str(),image.get()),"Cannot capture row fragment views");
    Fl::e_x=old_x; Fl::e_y=old_y; Fl::e_keysym=old_key; Fl::e_state=old_state; window.hide();
    std::cout<<"PASS spanning continuation UTF-8 edit/Undo, three-scale columns, protected row heights, repeated headers and shared views\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
