// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include "native_events.h"
#include "../layout/layout_compare.h"
#if defined(TYPELIOR_TEST_CAPTURE) && defined(TYPELIOR_PAGED_PREVIEW)
#include <FL/Fl.H>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace turjan;
namespace {
using Clock=std::chrono::steady_clock;
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
}
// Exercise actual ribbon/status/style dock and isolated automatic recovery, in
// addition to the widget/engine. No desktop input, source saves or user settings.
int Application::typing_probe(const std::filesystem::path& input,const std::filesystem::path& output,std::size_t requested_samples) {
    try {
        typelior_test::NativeEvents events;window_.show();
        require(load_docx(input,[](const auto&) {return true;}),"Typing probe Open failed");
        auto ready=[&] {
            const auto deadline=Clock::now()+std::chrono::seconds(120);
            while(!left_->layout() && session_->error().empty() && Clock::now()<deadline) Fl::wait(.001);
            require(bool(left_->layout()),"Typing probe layout unavailable");Fl::flush();
        };ready();const auto original=document_->checkpoint();show_styles();layout_chrome();Fl::check();Fl::flush();
        std::vector<ParagraphId> candidates;
        for(const auto& block:find_story(*document_->snapshot(),body_story).blocks) if(block.kind==BlockKind::paragraph) {
            const auto& paragraph=find_paragraph(*document_->snapshot(),block.id);
            if(paragraph.text.size()>=40 && paragraph.text.size()<=2000 && !paragraph.list && paragraph.text.find(note_reference_character)==std::string::npos) candidates.push_back(paragraph.id);
        }
        require(!candidates.empty(),"Typing probe requires ordinary body text");
        std::ofstream csv(output/"host-timings.csv");csv<<"position,operation,trial,event_to_flush_ms,handle_ms,immediate\n";
        std::vector<double> samples;
        const std::vector<std::pair<std::string,ParagraphId>> targets{{"top",candidates.front()},{"middle",candidates[candidates.size()/2]},{"end",candidates.back()}};
        std::size_t target_index=0;
        while(requested_samples ? samples.size()<requested_samples : target_index<targets.size()) {
            const auto& [name,id]=targets[target_index++%targets.size()];
            left_->select({{{id,0}},{{id,0}}});
            for(std::size_t page=0;page<left_->layout()->pages.size();++page) {
                bool found=false;for(const auto& line:left_->layout()->pages[page].lines) if(line.paragraph==id) {
                    const auto box=left_->page_rectangle(page);
                    left_->scroll_to(left_->scroll_x(),left_->scroll_y()+box.y+line.top*left_->zoom()/15.-left_->y()-left_->h()/3.);found=true;break;
                }
                if(found) break;
            }
            left_->focus_editor();Fl::check();Fl::flush();
            const auto source=find_paragraph(*document_->snapshot(),id).text;
            auto measure=[&](const char* operation,int trial,auto action) {
                const auto start=Clock::now();require(action()==1,"Host native event unhandled");
                const auto handle=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                const bool immediate=bool(left_->layout());ready();
                const auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();samples.push_back(elapsed);
                csv<<name<<','<<operation<<','<<trial<<','<<elapsed<<','<<handle<<','<<immediate<<'\n';
                if(!requested_samples || samples.size()%128==0) csv.flush();
                if(!requested_samples) std::cout<<name<<' '<<operation<<" HOST_EVENT_TO_FLUSH "<<elapsed<<" HANDLE "<<handle<<" IMMEDIATE "<<immediate<<'\n'<<std::flush;
                else if(samples.size()%1024==0) std::cout<<"PROGRESS "<<samples.size()<<'/'<<requested_samples<<'\n'<<std::flush;
            };
            if(!requested_samples) for(int n=0;n<12;++n) {
                measure("insert",n,[&] {return typelior_test::NativeEvents::text(*left_->child(0),'x');});
                require(find_paragraph(*document_->snapshot(),id).text=="x"+source,"Host insert lost source");
                measure("backspace",n,[&] {return typelior_test::NativeEvents::key(*left_->child(0),FL_BackSpace);});
                require(find_paragraph(*document_->snapshot(),id).text==source,"Host deletion lost source");
            }
            std::string prefix;const std::string pattern="abc def ";
            const auto count=requested_samples ? std::min<std::size_t>(64,(requested_samples-samples.size())/2) : 48;
            if(requested_samples && !count) break;
            for(std::size_t n=0;n<count;++n) {
                const auto value=pattern[std::size_t(n)%pattern.size()];prefix+=value;
                measure("burst",int(n),[&] {return typelior_test::NativeEvents::text(*left_->child(0),value);});
                require(find_paragraph(*document_->snapshot(),id).text==prefix+source,"Host burst reordered source");
            }
            if(requested_samples) for(std::size_t n=0;n<count;++n) {
                measure("erase",int(n),[&] {return typelior_test::NativeEvents::key(*left_->child(0),FL_BackSpace);});
                prefix.pop_back();require(find_paragraph(*document_->snapshot(),id).text==prefix+source,"Endurance deletion lost source");
            }
        }
        csv.flush();
        if(requested_samples) {
            const auto final=document_->checkpoint();
            require(final.next_id==original.next_id && final.state->paragraphs.size()==original.state->paragraphs.size(),"Endurance changed source identities");
            for(std::size_t n=0;n<final.state->paragraphs.size();++n)
                require(final.state->paragraphs[n]->id==original.state->paragraphs[n]->id && final.state->paragraphs[n]->text==original.state->paragraphs[n]->text,"Endurance changed original document text");
        }
        typelior_test::require_same_layout(*session_->result(),layout_document(document_->snapshot(),*session_->font_bindings()));
        std::cout<<"PASS current source identities/text and independent final cold geometry\n";
        std::sort(samples.begin(),samples.end());
        std::cout<<"HOST SAMPLES "<<samples.size()<<" UNDER_10 "<<std::count_if(samples.begin(),samples.end(),[](double value) {return value<10;})
            <<" MEDIAN "<<samples[samples.size()/2]<<" P95 "<<samples[(samples.size()*95+99)/100-1]
            <<" P99 "<<samples[(samples.size()*99+99)/100-1]<<" P999 "<<samples[(samples.size()*999+999)/1000-1]
            <<" P9999 "<<samples[(samples.size()*9999+9999)/10000-1]<<" MAX "<<samples.back()<<'\n';
        window_.hide();return 0;
    } catch(const std::exception& error) {window_.hide();std::cerr<<error.what()<<'\n';return 1;}
}
#endif
