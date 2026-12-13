// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include "../layout/layout_compare.h"
#if defined(TYPELIOR_TEST_CAPTURE) && defined(TYPELIOR_PAGED_PREVIEW)
#include <FL/Fl.H>
#include <fltk_utils/optional_number.h>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace turjan;
namespace {
using Clock=std::chrono::steady_clock;
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Borrow only controls in this process's currently owned modal hierarchy.
Fl_Widget* control(Fl_Group& group,std::string_view label) {
    for(int n=0;n<group.children();++n) {
        auto* child=group.child(n);
        if(child->label() && label==child->label()) return child;
        if(auto* nested=dynamic_cast<Fl_Group*>(child)) if(auto* found=control(*nested,label)) return found;
    }
    return nullptr;
}
struct SplitDecision {Clock::time_point accepted;bool clicked=false;};
// Invoke the real OK callback, without desktop input or another process's window.
void accept_split(void* context) {
    auto& decision=*static_cast<SplitDecision*>(context);
    auto* modal=Fl::modal();require(modal,"Split probe modal missing");
    auto* columns=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Columns"));
    auto* ok=control(*modal,"OK");require(columns && ok,"Split probe controls missing");
    columns->value(2);decision.clicked=true;decision.accepted=Clock::now();ok->do_callback();
}
}
// Exercise the real host workflow, including post-OK validation, commit,
// current layout, status/ribbon refresh and visible painting. Cold checks follow.
int Application::split_probe(const std::filesystem::path& input,const std::filesystem::path& output) {
    try {
        window_.show();require(load_docx(input,[](const auto&) {return true;}),"Split probe Open failed");
        auto ready=[&] {
            const auto deadline=Clock::now()+std::chrono::seconds(120);
            while(!left_->layout() && session_->error().empty() && Clock::now()<deadline) Fl::wait(.001);
            require(bool(left_->layout()),"Split probe layout unavailable");Fl::flush();
        };ready();const auto original=document_->checkpoint();
        std::vector<std::pair<ObjectId,StoryId>> targets;
        for(const auto& table:original.state->tables) if(table.columns<=32 && !table.cells.empty()) targets.emplace_back(table.id,table.cells.front());
        require(targets.size()>=3,"Split probe needs three tables");
        std::ofstream csv(output/"host-timings.csv");csv<<"target,ok_to_flush_ms\n";
        for(auto index:{std::size_t{0},targets.size()/2,targets.size()-1}) {
            const auto [table,cell]=targets[index];left_->select_cells(table,cell,cell);
            const auto layout=left_->layout();bool located=false;
            for(std::size_t page=0;page<layout->pages.size() && !located;++page) for(const auto& box:layout->pages[page].cells) if(box.story==cell) {
                const auto rectangle=left_->page_rectangle(page);
                left_->scroll_to(left_->scroll_x(),left_->scroll_y()+rectangle.y+box.top*left_->zoom()/15.-left_->y()-left_->h()/3.);located=true;break;
            }
            require(located,"Split probe target has no geometry");Fl::check();Fl::flush();
            const auto count=find_table(*document_->snapshot(),table).cells.size();SplitDecision decision;
            Fl::add_timeout(.02,accept_split,&decision);execute(cells_split);Fl::remove_timeout(accept_split,&decision);
            ready();const auto time=std::chrono::duration<double,std::milli>(Clock::now()-decision.accepted).count();
            require(decision.clicked && find_table(*document_->snapshot(),table).cells.size()==count+1,"Host split did not add one cell");
            csv<<index<<','<<time<<'\n';csv.flush();std::cout<<index<<" HOST_OK_TO_FLUSH "<<time<<" ms\n"<<std::flush;
            typelior_test::require_same_layout(*left_->layout(),layout_document(document_->snapshot(),*session_->font_bindings()));
            require(document_->undo(),"Host split Undo missing");ready();
            require(document_->snapshot()->paragraphs==original.state->paragraphs && find_table(*document_->snapshot(),table).cells==find_table(*original.state,table).cells,"Host split Undo changed original source");
        }
        std::cout<<"PASS actual split dialog, current geometry/painting and Undo at three positions\n";
        window_.hide();return 0;
    }catch(const std::exception& error) {window_.hide();std::cerr<<error.what()<<'\n';return 1;}
}
#endif
