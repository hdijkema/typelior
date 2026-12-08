// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include "../ui/native_events.h"
#include <FL/Fl_Double_Window.H>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
using namespace turjan;
using namespace fltk_writer;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
// Poll current source, not a timed sleep or a previous view's retained picture.
void ready(LayoutSession& session,Fl_Paged_Writer_View& first,Fl_Paged_Writer_View& second) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!session.result() && session.error().empty() && std::chrono::steady_clock::now()<end)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    first.refresh(); second.refresh();
    require(first.layout() && second.layout(),"Rotated layout did not publish");
}
}
// Synthetic event qualification only. No OS keyboard, user document or clipboard.
int main(int argc,char** argv) {
    try {
        require(argc==2,"Supply the pinned font");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        auto document=std::make_shared<Document>(); StoryId owner=0; ParagraphId paragraph=0;
        document->edit("Rotated navigation fixture",[&](Edit& edit) {
            edit.set_page({7200,7200,300,300,300,300});
            const auto table=edit.insert_table(body_story,1,1,2);
            owner=find_table(edit.state(),table).cells.front();
            paragraph=find_story(edit.state(),owner).blocks.front().id;
            edit.insert({paragraph,0},"First\nSecond\nThird");
            edit.set_cell_text_direction(owner,CellTextDirection::clockwise);
        });
        auto session=std::make_shared<LayoutSession>(document,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
        typelior_test::NativeEvents events;
        Fl_Double_Window window(500,600,"Synthetic rotated navigation - first");
        auto* first=new Fl_Paged_Writer_View(0,0,500,600,session);
        window.end();
        Fl_Double_Window other(500,600,"Synthetic rotated navigation - second");
        auto* second=new Fl_Paged_Writer_View(0,0,500,600,session);
        other.end(); window.show(); other.show(); Fl::check();
        int checks=0;
        for(bool compact:{false,true}) for(auto direction:{CellTextDirection::clockwise,CellTextDirection::counterclockwise}) {
            document->edit("Change rotation",[&](Edit& edit) { edit.set_cell_text_direction(owner,direction);
                edit.set_table_row_height(find_story(edit.state(),owner).owner,0,compact ? TableRowHeight{} : TableRowHeight{RowHeightRule::minimum,1600}); });
            ready(*session,*first,*second);
            std::vector<std::pair<std::size_t,std::size_t>> columns;
            for(const auto& page:first->layout()->pages) for(const auto& line:page.lines)
                if(line.paragraph==paragraph) columns.emplace_back(line.first,line.last);
            require(columns.size()>1,"Rotated fixture has no second visible column");
            const auto [next_first,next_last]=columns[1];
            const int next=direction==CellTextDirection::clockwise ? FL_Left : FL_Right;
            const int previous=direction==CellTextDirection::clockwise ? FL_Right : FL_Left;
            const int along=direction==CellTextDirection::clockwise ? FL_Down : FL_Up;
            for(double zoom:{.75,1.,1.25,1.5}) {
                first->zoom(zoom); second->zoom(zoom);
                for(int cycle=0;cycle<25;++cycle) for(auto* view:{first,second}) {
                    view->select({{{paragraph,0}},{{paragraph,0}}}); view->focus_editor();
                    const auto before=document->snapshot();
                    auto key=[&](int code,int modifiers=0) {
                        // Model an unrelated preceding native text event. A complete
                        // non-text injection must replace its payload, not reuse it.
                        char sentinel[]="X";
                        const auto old_key=Fl::e_keysym,old_state=Fl::e_state,old_length=Fl::e_length,old_composition=Fl::compose_state;
                        auto* old_text=Fl::e_text;
                        auto restore=[&] {
                            Fl::e_keysym=old_key; Fl::e_state=old_state; Fl::e_length=old_length;
                            Fl::e_text=old_text; Fl::compose_state=old_composition;
                        };
                        Fl::e_text=sentinel; Fl::e_length=1; Fl::e_keysym=code; Fl::e_state=modifiers;
                        Fl::compose_state=3;
                        try { typelior_test::NativeEvents::key(*view->child(0),code,modifiers); }
                        catch(...) { restore(); throw; }
                        const bool restored=Fl::e_text==sentinel && Fl::e_length==1 && Fl::compose_state==3;
                        restore();
                        require(restored,"Non-text injection did not restore its incoming event payload");
                        if(document->snapshot()!=before)
                            std::cerr<<"Arrow changed synthetic source revision "<<before->revision<<" -> "<<document->snapshot()->revision<<'\n';
                        require(document->snapshot()==before,"A non-text arrow authored text instead of navigating");
                    };
                    key(next);
                    require(view->selection().last.position.paragraph==paragraph && view->selection().last.position.byte_offset>=next_first && view->selection().last.position.byte_offset<=next_last,"Across-axis navigation missed second line");
                    const auto next_offset=view->selection().last.position.byte_offset;
                    key(previous);
                    if(view->selection().last.position.byte_offset!=0) {
                        std::cerr<<"Reverse direction="<<int(direction)<<" next="<<next_offset<<" actual="<<view->selection().last.position.byte_offset<<'\n';
                        if(const auto layout=view->layout()) for(const auto& page:layout->pages) for(const auto& line:page.lines) if(line.paragraph==paragraph) {
                            const auto box=line_bounds(line);
                            std::cerr<<"line "<<line.first<<":"<<line.last<<" box="<<box.x<<","<<box.y<<","<<box.width<<","<<box.height<<'\n';
                        }
                    }
                    require(view->selection().last.position.byte_offset==0,"Across-axis reverse lost first line");
                    key(along); require(view->selection().last.position.byte_offset==1,"Along-axis navigation missed next grapheme");
                    view->select({{{paragraph,0}},{{paragraph,0}}});
                    key(next,FL_SHIFT);
                    require(view->selection().first.position.byte_offset==0 && view->selection().last.position.byte_offset>=next_first && view->selection().last.position.byte_offset<=next_last,"Shift navigation lost selection anchor");
                    ++checks;
                }
            }
        }
        window.hide(); other.hide();
        std::cout<<"PASS "<<checks<<" rotated navigation cycles, both views/directions, zoom and Shift; no source edits\n";
        return 0;
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
