// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include "layout_compare.h"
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
// No GUI polling interval is hidden in this engine publication measurement.
std::shared_ptr<const LayoutResult> ready(LayoutSession& session) {
    const auto end=Clock::now()+std::chrono::seconds(120);
    while(!session.result() && session.error().empty() && Clock::now()<end) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    auto result=session.result();require(bool(result),session.error().empty() ? "Layout publication timed out" : session.error().c_str());return result;
}
// Reproduce the accepted split workflow at three source positions. Candidate
// admission/preflight and authored commit remain separately visible in timings.
void split_cells(const char* input,const std::filesystem::path& folder) {
    std::ofstream csv(folder/"timings.csv");csv<<"target,phase,milliseconds\n";
    auto imported=import_docx(typelior::read_docx_file(input));
    typelior::FontCatalog fonts(true);fonts.ensure_document(imported.checkpoint.state);
    auto document=std::make_shared<Document>(imported.checkpoint);
    LayoutSession session(document,fonts.bindings());ready(session);
    const auto original=document->checkpoint();
    const auto encoded=typelior::encode_checkpoint(original);
    std::vector<std::pair<ObjectId,StoryId>> targets;
    for(const auto& table:original.state->tables) if(table.columns<=32 && !table.cells.empty()) targets.emplace_back(table.id,table.cells.front());
    require(targets.size()>=3,"Split measurement needs three tables");
    for(auto index:{std::size_t{0},targets.size()/2,targets.size()-1}) {
        auto report=[&](const char* phase,Clock::time_point start) {const auto time=elapsed(start);csv<<index<<','<<phase<<','<<time<<'\n';csv.flush();std::cout<<index<<' '<<phase<<' '<<time<<" ms\n"<<std::flush;};
        const auto checkpoint=document->checkpoint();const auto [table,cell]=targets[index];
        auto action=[&](Edit& edit) {edit.split_table_cell(table,cell,1,2);};
        const auto start=Clock::now();auto phase=start;
        Document validation(checkpoint);report("candidate_admission",phase);
        phase=Clock::now();validation.edit("Split cell",action);report("candidate_edit",phase);
        phase=Clock::now();auto candidate=session.preview(validation.snapshot());report("preflight",phase);
        require(document->snapshot()==checkpoint.state,"Preflight changed authored state");
        phase=Clock::now();document->edit(checkpoint.state->revision,"Split cell",action);report("commit",phase);
        auto published=ready(session);report("accepted_to_publication",start);
        phase=Clock::now();typelior_test::require_same_layout(*published,layout_document(document->snapshot(),fonts.bindings()));report("independent_cold_control",phase);
        typelior_test::require_same_layout(candidate,layout_document(validation.snapshot(),fonts.bindings()));
        std::cout<<"REUSED "<<published->reused_paragraphs<<" MEASURED "<<published->measured_paragraphs<<'\n'<<std::flush;
        require(document->undo(),"Split Undo missing");ready(session);
        require(document->snapshot()->paragraphs==original.state->paragraphs,"Split Undo changed source paragraphs");
        // ID frontiers intentionally advance after Undo; every retained source
        // identity and serialized value must otherwise match the original.
        auto compare=document->checkpoint();compare.next_id=original.next_id;
        auto state=std::make_shared<DocumentState>(*compare.state);state->revision=original.state->revision;compare.state=state;
        require(typelior::encode_checkpoint(compare)==encoded,"Split Undo changed serialized source");
    }
    std::cout<<"PASS split preflight, current geometry, three positions and exact Undo\n";
}
}
// Explicit read-only input and fresh artifacts; timings do not claim OS latency.
int main(int argc,char** argv) {
    try {
        const bool split=argc==4 && std::string_view(argv[3])=="--split-cell";
        require(argc==3 || (argc==4 && (split || std::string_view(argv[3])=="--repeatable")),"Supply read-only DOCX and output directory");
        std::filesystem::path folder=argv[2];if(argc==4 && !split) folder/=std::to_string(Clock::now().time_since_epoch().count());
        require(!std::filesystem::exists(folder),"Choose fresh performance output");std::filesystem::create_directories(folder);
        if(split) {split_cells(argv[1],folder);return 0;}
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
        typelior_test::require_same_layout(*published,layout_document(document->snapshot(),fonts.bindings()));
        for(int repeat=0;repeat<5;++repeat) {
            start=Clock::now();document->edit("Measured cached text edit",[&](Edit& edit) {edit.insert({target,0},"x");});report("cached_transaction",start);published=ready(session);report("edit_to_publication",start);
            require(published->reused_paragraphs>0,"Text edit did not reuse measurements");
            std::cout<<"MEASURED "<<published->measured_paragraphs<<" REUSED "<<published->reused_paragraphs<<" CACHE_BYTES "<<published->measurement_cache_bytes<<'\n'<<std::flush;
        }
        typelior_test::require_same_layout(*published,layout_document(document->snapshot(),fonts.bindings()));
        for(int repeat=0;repeat<5;++repeat) document->undo();published=ready(session);
        require(document->snapshot()->paragraphs==original->paragraphs,"Cached Undo changed source");typelior_test::require_same_layout(*published,layout_document(original,fonts.bindings()));
        auto replacement=fonts.bindings();const auto& character=find_paragraph(*original,target).style.character;
        for(auto& binding:replacement) if(binding.family==character.family && binding.bold==character.bold && binding.italic==character.italic) {
            const auto face=binding.faces.front();const auto synthesis=face.synthesis();binding.faces.front()=FontFace(face.bytes(),face.index(),face.variations(),{!synthesis.bold,synthesis.italic});break;
        }
        session.set_fonts(replacement);published=ready(session);typelior_test::require_same_layout(*published,layout_document(document->snapshot(),replacement));
        start=Clock::now();const auto saved=export_docx(document->snapshot());report("export",start);
        std::ofstream output(folder/"saved.docx",std::ios::binary);output.write(reinterpret_cast<const char*>(saved.bytes.data()),saved.bytes.size());
        std::cout<<"PASS measured phases, shared recovery resources and text edit/Undo\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
