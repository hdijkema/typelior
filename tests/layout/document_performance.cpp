// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include <turjan/layout_session.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
using namespace turjan;
namespace {
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Cold geometry is the independent reference, excluding work counters.
void same(const LayoutResult& a,const LayoutResult& b) {
    require(a.pages.size()==b.pages.size() && a.issues.size()==b.issues.size(),"Cached pagination/issues changed");
    for(std::size_t p=0;p<a.pages.size();++p) {
        const auto& x=a.pages[p];const auto& y=b.pages[p];require(x.lines.size()==y.lines.size() && x.cells==y.cells && x.frames==y.frames && x.borders==y.borders,"Cached page structure changed");
        for(std::size_t n=0;n<x.lines.size();++n) {
            const auto& u=x.lines[n];const auto& v=y.lines[n];
            require(u.paragraph==v.paragraph && u.first==v.first && u.last==v.last && u.left==v.left && u.top==v.top && u.width==v.width && u.height==v.height && u.baseline==v.baseline && u.rotation==v.rotation && u.vertical_clip==v.vertical_clip && u.horizontal_clip==v.horizontal_clip && u.background==v.background && u.background_band==v.background_band && u.runs.size()==v.runs.size() && u.carets.size()==v.carets.size() && u.clusters.size()==v.clusters.size() && u.images==v.images && u.rules==v.rules,"Cached line appearance changed");
            for(std::size_t r=0;r<u.runs.size();++r) {
                const auto& c=u.runs[r];const auto& d=v.runs[r];require(c.style==d.style && c.x==d.x && c.shaped.text==d.shaped.text && c.shaped.size==d.shaped.size && c.shaped.glyphs.size()==d.shaped.glyphs.size(),"Cached shaping input changed");
                for(std::size_t g=0;g<c.shaped.glyphs.size();++g) {
                    const auto& i=c.shaped.glyphs[g];const auto& j=d.shaped.glyphs[g];
                    require(i.id==j.id && i.cluster==j.cluster && i.advance_x==j.advance_x && i.advance_y==j.advance_y && i.offset_x==j.offset_x && i.offset_y==j.offset_y && i.ligature_carets==j.ligature_carets,"Cached glyph positions changed");
                }
            }
            for(std::size_t c=0;c<u.carets.size();++c) require(u.carets[c].byte_offset==v.carets[c].byte_offset && u.carets[c].x==v.carets[c].x && u.carets[c].approximate==v.carets[c].approximate,"Cached carets changed");
            for(std::size_t c=0;c<u.clusters.size();++c) require(u.clusters[c].first==v.clusters[c].first && u.clusters[c].last==v.clusters[c].last && u.clusters[c].left==v.clusters[c].left && u.clusters[c].right==v.clusters[c].right,"Cached clusters changed");
        }
    }
}
// No GUI polling interval is hidden in this engine publication measurement.
std::shared_ptr<const LayoutResult> ready(LayoutSession& session) {
    const auto end=Clock::now()+std::chrono::seconds(120);
    while(!session.result() && session.error().empty() && Clock::now()<end) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    auto result=session.result();require(bool(result),session.error().empty() ? "Layout publication timed out" : session.error().c_str());return result;
}
}
// Explicit read-only input and fresh artifacts; timings do not claim OS latency.
int main(int argc,char** argv) {
    try {
        require(argc==3 || (argc==4 && std::string_view(argv[3])=="--repeatable"),"Supply read-only DOCX and output directory");
        std::filesystem::path folder=argv[2];if(argc==4) folder/=std::to_string(Clock::now().time_since_epoch().count());
        require(!std::filesystem::exists(folder),"Choose fresh performance output");std::filesystem::create_directories(folder);
        std::ofstream csv(folder/"timings.csv");csv<<"phase,milliseconds\n";
        auto report=[&](const char* phase,Clock::time_point start) {const auto time=elapsed(start);csv<<phase<<','<<time<<'\n';csv.flush();std::cout<<phase<<' '<<time<<" ms\n"<<std::flush;};
        auto start=Clock::now();auto imported=import_docx(typelior::read_docx_file(argv[1]));report("import",start);
        start=Clock::now();const auto encoded=typelior::encode_checkpoint(imported.checkpoint);report("encode",start);
        start=Clock::now();auto checkpoint=typelior::decode_checkpoint(encoded);report("decode",start);require(typelior::encode_checkpoint(checkpoint)==encoded,"Recovery changed performance input");
        start=Clock::now();typelior::FontCatalog fonts(true);fonts.ensure_document(checkpoint.state);report("fonts",start);
        start=Clock::now();auto layout=layout_document(checkpoint.state,fonts.bindings());report("cold_layout",start);
        std::cout<<"PAGES "<<layout.pages.size()<<" PARAGRAPHS "<<checkpoint.state->paragraphs.size()<<" TABLES "<<checkpoint.state->tables.size()<<" ISSUES "<<layout.issues.size()<<" CHECKPOINT_BYTES "<<encoded.size()<<'\n'<<std::flush;
        auto document=std::make_shared<Document>(checkpoint);const auto original=document->snapshot();ParagraphId target=0;
        for(const auto& block:find_story(*original,body_story).blocks) if(block.kind==BlockKind::paragraph && !find_paragraph(*original,block.id).text.empty() && find_paragraph(*original,block.id).text.find(note_reference_character)==std::string::npos) {target=block.id;break;}
        require(target!=0,"Performance input needs body text");
        start=Clock::now();document->edit("Measured isolated text edit",[&](Edit& edit) {edit.insert({target,0},"x");});report("transaction",start);
        start=Clock::now();layout=layout_document(document->snapshot(),fonts.bindings());report("edited_cold_layout",start);
        document->undo();require(document->snapshot()->paragraphs==original->paragraphs,"Measured edit Undo lost input");
        start=Clock::now();LayoutSession session(document,fonts.bindings());auto published=ready(session);report("session_initial",start);
        same(*published,layout_document(document->snapshot(),fonts.bindings()));
        for(int repeat=0;repeat<5;++repeat) {
            start=Clock::now();document->edit("Measured cached text edit",[&](Edit& edit) {edit.insert({target,0},"x");});report("cached_transaction",start);published=ready(session);report("edit_to_publication",start);
            require(published->reused_paragraphs>0,"Text edit did not reuse measurements");
            std::cout<<"MEASURED "<<published->measured_paragraphs<<" REUSED "<<published->reused_paragraphs<<" CACHE_BYTES "<<published->measurement_cache_bytes<<'\n'<<std::flush;
        }
        same(*published,layout_document(document->snapshot(),fonts.bindings()));
        for(int repeat=0;repeat<5;++repeat) document->undo();published=ready(session);
        require(document->snapshot()->paragraphs==original->paragraphs,"Cached Undo changed source");same(*published,layout_document(original,fonts.bindings()));
        auto replacement=fonts.bindings();const auto& character=find_paragraph(*original,target).style.character;
        for(auto& binding:replacement) if(binding.family==character.family && binding.bold==character.bold && binding.italic==character.italic) {
            const auto face=binding.faces.front();const auto synthesis=face.synthesis();binding.faces.front()=FontFace(face.bytes(),face.index(),face.variations(),{!synthesis.bold,synthesis.italic});break;
        }
        session.set_fonts(replacement);published=ready(session);same(*published,layout_document(document->snapshot(),replacement));
        start=Clock::now();const auto saved=export_docx(document->snapshot());report("export",start);
        std::ofstream output(folder/"saved.docx",std::ios::binary);output.write(reinterpret_cast<const char*>(saved.bytes.data()),saved.bytes.size());
        std::cout<<"PASS measured phases, shared recovery resources and text edit/Undo\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
