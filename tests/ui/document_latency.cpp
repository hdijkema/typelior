// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "font_catalog.h"
#include "native_events.h"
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
// Test-owned text payload, restored before any subsequent native event.
void type(Fl_Widget& widget) {
    const auto number=Fl::e_number,key=Fl::e_keysym,original=Fl::e_original_keysym,state=Fl::e_state,length=Fl::e_length,composition=Fl::compose_state;
    auto* before=Fl::e_text;char text[]{'x',0};
    auto restore=[&] {Fl::e_number=number;Fl::e_keysym=key;Fl::e_original_keysym=original;Fl::e_state=state;Fl::e_length=length;Fl::compose_state=composition;Fl::e_text=before;};
    Fl::e_number=FL_KEYDOWN;Fl::e_keysym='x';Fl::e_original_keysym='x';Fl::e_state=0;Fl::e_length=1;Fl::e_text=text;Fl::compose_state=0;
    try {require(widget.handle(FL_KEYDOWN)==1,"Native text event unhandled");restore();}catch(...) {restore();throw;}
}
// Allow normal widget timers to publish; flush only the fixture-owned windows.
// This measures event-to-flush, not display compositor/physical keyboard latency.
void visible(Fl_Paged_Writer_View& a,Fl_Paged_Writer_View& b) {
    const auto end=Clock::now()+std::chrono::seconds(120);
    while((!a.layout() || !b.layout()) && a.session()->error().empty() && Clock::now()<end) Fl::wait(.001);
    require(a.layout() && b.layout(),"Native current layout unavailable");Fl::flush();
    require(a.layout()->document==a.session()->document()->snapshot() && b.layout()==a.layout(),"Native views published different revisions");
}
}
int main(int argc,char** argv) {
    try {
        require(argc==3 || (argc==4 && std::string_view(argv[3])=="--repeatable"),"Supply read-only DOCX and fresh output directory");
        std::filesystem::path folder=argv[2];if(argc==4) folder/=std::to_string(Clock::now().time_since_epoch().count());
        require(!std::filesystem::exists(folder),"Choose fresh native timing directory");std::filesystem::create_directories(folder);
        typelior_test::NativeEvents input;
        auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(argv[1])).checkpoint);const auto original=document->snapshot();
        typelior::FontCatalog fonts(true);fonts.ensure_document(original);auto session=std::make_shared<LayoutSession>(document,fonts.bindings());
        Fl_Double_Window first(650,700,"Owned input latency proof");auto* left=new Fl_Paged_Writer_View(0,0,650,700,session);first.end();
        Fl_Double_Window second(650,700,"Owned shared latency proof");auto* right=new Fl_Paged_Writer_View(0,0,650,700,session);second.end();first.show();second.show();visible(*left,*right);
        ParagraphId target=0;for(const auto& block:find_story(*original,body_story).blocks) if(block.kind==BlockKind::paragraph && !find_paragraph(*original,block.id).text.empty() && find_paragraph(*original,block.id).text.find(note_reference_character)==std::string::npos) {target=block.id;break;}
        require(target!=0,"Native timing input needs body text");left->select({{{target,0}},{{target,0}}});left->focus_editor();
        std::ofstream csv(folder/"timings.csv");csv<<"trial,event_to_flush_ms,measured,reused\n";
        const auto text=find_paragraph(*original,target).text;
        for(int repeat=0;repeat<5;++repeat) {
            const auto start=Clock::now();type(*left->child(0));visible(*left,*right);
            const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            require(find_paragraph(*document->snapshot(),target).text==std::string(repeat+1,'x')+text,"Native typing lost/reordered text");
            const auto layout=session->result();csv<<repeat<<','<<ms<<','<<layout->measured_paragraphs<<','<<layout->reused_paragraphs<<'\n';csv.flush();
            std::cout<<"EVENT_TO_FLUSH "<<ms<<" ms MEASURED "<<layout->measured_paragraphs<<" REUSED "<<layout->reused_paragraphs<<'\n'<<std::flush;
        }
        require(left->cached_bytes()>0 && right->cached_bytes()>0,"Native flush did not retain visible page tiles");
        document->undo();visible(*left,*right);require(document->snapshot()->paragraphs==original->paragraphs,"Native grouped Undo lost source");
        first.hide();second.hide();std::cout<<"PASS current shared views, five text events, owned flush and grouped Undo\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
