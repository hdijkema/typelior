// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "font_catalog.h"
#include "native_events.h"
#include "../layout/layout_compare.h"
#include <algorithm>
#include <fltk_writer/paged_view.h>
#include <FL/Fl_Double_Window.H>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace turjan;
using fltk_writer::Fl_Paged_Writer_View;
namespace {
using Clock=std::chrono::steady_clock;
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
void type(Fl_Widget& widget,char value='x') {require(typelior_test::NativeEvents::text(widget,value)==1,"Native text event unhandled");}
// Allow normal widget timers to publish; flush only the fixture-owned windows.
// This measures event-to-flush, not display compositor/physical keyboard latency.
void visible(Fl_Paged_Writer_View& a,Fl_Paged_Writer_View& b) {
    const auto end=Clock::now()+std::chrono::seconds(120);
    while((!a.layout() || !b.layout()) && a.session()->error().empty() && Clock::now()<end) Fl::wait(.001);
    require(a.layout() && b.layout(),"Native current layout unavailable");Fl::flush();
    require(a.layout()->document==a.session()->document()->snapshot() && b.layout()==a.layout(),"Native views published different revisions");
}
}
// No source-name special cases: the same path accepts synthetic and explicit
// read-only private inputs. Full geometry comparisons occur outside timing.
int main(int argc,char** argv) {
    try {
        const bool campaign=argc==4 && std::string_view(argv[3])=="--campaign";
        require(argc==3 || (argc==4 && (campaign || std::string_view(argv[3])=="--repeatable")),"Supply read-only DOCX and fresh output directory");
        std::filesystem::path folder=argv[2];if(argc==4 && !campaign) folder/=std::to_string(Clock::now().time_since_epoch().count());
        require(!std::filesystem::exists(folder),"Choose fresh native timing directory");std::filesystem::create_directories(folder);
        typelior_test::NativeEvents input;
        auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(argv[1])).checkpoint);const auto original=document->snapshot();
        std::cout<<"INPUT PARAGRAPHS "<<original->paragraphs.size()<<" TABLES "<<original->tables.size()<<'\n'<<std::flush;
        struct Stamps {Clock::time_point committed,layout,views;} stamps;
        auto committed=document->observe([](void* data,const Change&) noexcept {static_cast<Stamps*>(data)->committed=Clock::now();},&stamps);
        typelior::FontCatalog fonts(true);fonts.ensure_document(original);auto session=std::make_shared<LayoutSession>(document,fonts.bindings());
        auto laid_out=document->observe([](void* data,const Change&) noexcept {static_cast<Stamps*>(data)->layout=Clock::now();},&stamps);
        Fl_Double_Window first(650,700,"Owned input latency proof");auto* left=new Fl_Paged_Writer_View(0,0,650,700,session);first.end();
        Fl_Double_Window second(650,700,"Owned shared latency proof");auto* right=new Fl_Paged_Writer_View(0,0,650,700,session);second.end();first.show();second.show();visible(*left,*right);
        auto refreshed=document->observe([](void* data,const Change&) noexcept {static_cast<Stamps*>(data)->views=Clock::now();},&stamps);
        std::vector<ParagraphId> candidates;
        for(const auto& block:find_story(*original,body_story).blocks) if(block.kind==BlockKind::paragraph) {
            const auto& p=find_paragraph(*original,block.id);
            if(!p.text.empty() && p.text.find(note_reference_character)==std::string::npos && (!campaign || (!p.list && p.text.size()>=40 && p.text.size()<=2000))) candidates.push_back(p.id);
        }
        require(!candidates.empty(),"Native timing input needs body text");
        const std::vector<std::pair<std::string,ParagraphId>> targets=campaign ?
            std::vector<std::pair<std::string,ParagraphId>>{{"top",candidates.front()},{"middle",candidates[candidates.size()/2]},{"end",candidates.back()}} :
            std::vector<std::pair<std::string,ParagraphId>>{{"top",candidates.front()}};
        std::ofstream csv(folder/"timings.csv");csv<<"position,operation,trial,event_to_flush_ms,handle_ms,commit_ms,layout_ms,views_ms,immediate,measured,reused\n";
        std::vector<double> samples;
        auto measure=[&](const std::string& location,const char* operation,int trial,auto action) {
            const auto start=Clock::now();action();
            const auto handle=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            const bool immediate=bool(left->layout()) && bool(right->layout());visible(*left,*right);
            const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            const auto result=session->result();samples.push_back(ms);
            const auto commit_ms=std::chrono::duration<double,std::milli>(stamps.committed-start).count();
            const auto layout_ms=std::chrono::duration<double,std::milli>(stamps.layout-stamps.committed).count();
            const auto views_ms=std::chrono::duration<double,std::milli>(stamps.views-stamps.layout).count();
            csv<<location<<','<<operation<<','<<trial<<','<<ms<<','<<handle<<','<<commit_ms<<','<<layout_ms<<','<<views_ms<<','<<immediate<<','<<result->measured_paragraphs<<','<<result->reused_paragraphs<<'\n';csv.flush();
            std::cout<<location<<' '<<operation<<" EVENT_TO_FLUSH "<<ms<<" ms HANDLE "<<handle<<" ms IMMEDIATE "<<immediate<<'\n'<<std::flush;
        };
        auto reveal=[&](Fl_Paged_Writer_View& view,ParagraphId target) {
            view.select({{{target,0}},{{target,0}}});
            const auto layout=view.layout();
            for(std::size_t page=0;page<layout->pages.size();++page) for(const auto& line:layout->pages[page].lines) if(line.paragraph==target) {
                const auto box=view.page_rectangle(page);const auto y=box.y+line.top*view.zoom()/15.;
                view.scroll_to(view.scroll_x(),view.scroll_y()+y-view.y()-view.h()/3.);return;
            }
            throw std::runtime_error("Timing target has no visible line");
        };
        for(const auto& [location,target]:targets) {
            reveal(*left,target);reveal(*right,target);left->focus_editor();Fl::check();Fl::flush();
            const auto original_text=find_paragraph(*document->snapshot(),target).text;
            if(campaign) for(int repeat=0;repeat<12;++repeat) {
                measure(location,"insert",repeat,[&] {type(*left->child(0));});
                require(find_paragraph(*document->snapshot(),target).text=="x"+original_text,"Native insert lost/reordered text");
                measure(location,"backspace",repeat,[&] {typelior_test::NativeEvents::key(*left->child(0),FL_BackSpace);});
                require(find_paragraph(*document->snapshot(),target).text==original_text,"Native backspace lost source");
            }
            typelior_test::require_same_layout(*session->result(),layout_document(document->snapshot(),fonts.bindings()));
            const auto before=document->snapshot();std::string prefix;
            const std::string pattern="abc def ";
            for(int repeat=0;repeat<(campaign ? 48 : 5);++repeat) {
                const auto value=campaign ? pattern[std::size_t(repeat)%pattern.size()] : 'x';prefix+=value;
                measure(location,"burst",repeat,[&] {type(*left->child(0),value);});
                require(find_paragraph(*document->snapshot(),target).text==prefix+original_text,"Native burst lost/reordered text");
            }
            typelior_test::require_same_layout(*session->result(),layout_document(document->snapshot(),fonts.bindings()));
            require(left->cached_bytes()>0 && right->cached_bytes()>0,"Native flush did not retain visible tiles");
            int groups=0;
            while(document->snapshot()->paragraphs!=before->paragraphs && document->can_undo() && groups++<48) document->undo();
            visible(*left,*right);require(document->snapshot()->paragraphs==before->paragraphs,"Native Undo lost source");
            std::cout<<"UNDO_GROUPS "<<groups<<'\n';
        }
        std::sort(samples.begin(),samples.end());const auto under=std::count_if(samples.begin(),samples.end(),[](double value) {return value<10;});
        std::cout<<"SAMPLES "<<samples.size()<<" UNDER_10 "<<under<<" MEDIAN "<<samples[samples.size()/2]<<" P95 "<<samples[(samples.size()-1)*95/100]<<" MAX "<<samples.back()<<'\n';
        first.hide();second.hide();std::cout<<"PASS current shared views, source, cold geometry, owned flush and grouped Undo\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
