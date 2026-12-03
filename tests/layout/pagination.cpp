// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
std::string text(int count) {
    std::string result;
    for(int i=0;i<count;++i) { if(i) result+='\n'; result+="Line"; }
    return result;
}
// Exact line height makes page boundaries independent of the test font metrics;
// production shaping, grapheme positions, flow and rendering remain exercised.
std::shared_ptr<Document> fixture(int leading,int count,ParagraphLayout flow) {
    auto document=std::make_shared<Document>();
    document->edit("Pagination fixture",[&](Edit& edit) {
        edit.set_page({9000,800,100,100,100,100});
        ParagraphStyle style; style.layout.line_spacing={LineSpacingRule::exact,100};
        if(leading) { edit.insert({1,0},text(leading)); edit.set_style(1,style); }
        const auto id=leading ? edit.append_paragraph(text(count)) : ParagraphId{1};
        if(!leading) edit.insert({1,0},text(count));
        style.layout=flow; style.layout.line_spacing={LineSpacingRule::exact,100}; edit.set_style(id,style);
    });
    return document;
}
std::vector<std::size_t> counts(const LayoutResult& layout,ParagraphId id) {
    std::vector<std::size_t> result;
    for(const auto& page:layout.pages) {
        std::size_t count=0;
        for(const auto& line:page.lines) if(line.paragraph==id) ++count;
        result.push_back(count);
    }
    return result;
}
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and explicit output directory");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        FontFace face(bytes); const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{face}}};
        ParagraphLayout flow;
        auto legacy=fixture(5,5,flow);
        require(counts(layout_document(legacy->snapshot(),fonts),2)==std::vector<std::size_t>{1,4},"Legacy pagination changed");
        flow.widow_control=true;
        auto widow=fixture(0,7,flow);
        const auto balanced=layout_document(widow->snapshot(),fonts);
        require(counts(balanced,1)==std::vector<std::size_t>{5,2},"A lone final line was not moved with its predecessor");
        auto orphan=fixture(5,5,flow);
        require(counts(layout_document(orphan->snapshot(),fonts),2)==std::vector<std::size_t>{0,5},"A lone opening line stayed at the page bottom");
        auto three=fixture(4,3,flow);
        require(counts(layout_document(three->snapshot(),fonts),2)==std::vector<std::size_t>{0,3},"Three-line paragraph violated the two-line minimum");
        flow.keep_lines=true;
        auto kept=fixture(4,4,flow);
        require(counts(layout_document(kept->snapshot(),fonts),2)==std::vector<std::size_t>{0,4},"Keep-lines split a paragraph that fits a fresh page");
        auto oversized=fixture(0,13,flow);
        require(counts(layout_document(oversized->snapshot(),fonts),1)==std::vector<std::size_t>{6,5,2},"Oversized keep-lines did not progress with balanced fragments");
        auto tiny=fixture(0,3,flow);
        tiny->edit("Tiny body",[](Edit& edit) { edit.set_page({9000,300,100,100,100,100}); });
        require(counts(layout_document(tiny->snapshot(),fonts),1)==std::vector<std::size_t>{1,1,1},"Impossible widow minimum prevented progress");
        flow={}; flow.keep_with_next=true;
        auto chain=fixture(5,1,flow);
        ParagraphId second=0,third=0;
        chain->edit("Keep chain",[&](Edit& edit) {
            ParagraphStyle style; style.layout=flow; style.layout.line_spacing={LineSpacingRule::exact,100};
            second=edit.append_paragraph("Heading two"); edit.set_style(second,style);
            style.layout.keep_with_next=false; third=edit.append_paragraph(text(3)); edit.set_style(third,style);
        });
        const auto chained=layout_document(chain->snapshot(),fonts);
        const auto chain_checkpoint=chain->checkpoint();
        require(counts(chained,2)==std::vector<std::size_t>{0,1} && counts(chained,second)==std::vector<std::size_t>{0,1} &&
                counts(chained,third)==std::vector<std::size_t>{0,3},"Heading chain was separated from its following text");
        auto tail=fixture(0,6,flow);
        tail->edit("Following paragraph",[](Edit& edit) {
            ParagraphStyle style; style.layout.line_spacing={LineSpacingRule::exact,100}; const auto id=edit.append_paragraph("Following"); edit.set_style(id,style);
        });
        require(counts(layout_document(tail->snapshot(),fonts),1)==std::vector<std::size_t>{5,1},"Oversized chain did not reserve the final line with its follower");
        for(bool keep : {false,true}) {
            flow.widow_control=true; flow.keep_lines=keep;
            auto conflict=fixture(0,3,flow);
            conflict->edit("Oversized combination",[](Edit& edit) {
                ParagraphStyle style; style.layout.line_spacing={LineSpacingRule::exact,100}; style.layout.keep_lines=true;
                const auto id=edit.append_paragraph(text(4)); edit.set_style(id,style);
            });
            require(counts(layout_document(conflict->snapshot(),fonts),1)==std::vector<std::size_t>{3,0},
                    "Keep-next broke an otherwise feasible widow/keep-lines constraint");
        }
        flow={}; flow.keep_with_next=true;
        chain->edit("Explicit break wins",[&](Edit& edit) {
            auto style=find_paragraph(edit.state(),second).style; style.layout.page_break_before=true; edit.set_style(second,style);
        });
        const auto explicit_break=layout_document(chain->snapshot(),fonts);
        require(counts(explicit_break,2)==std::vector<std::size_t>{1,0},"Keep-next overrode an explicit page break");
        auto table=fixture(0,5,flow);
        table->edit("Following table",[](Edit& edit) { edit.insert_table(body_story,1,1,1); });
        const auto table_flow=layout_document(table->snapshot(),fonts);
        require(table_flow.pages.size()==2 && !table_flow.pages[1].cells.empty() && counts(table_flow,1).back()>0,
                "Paragraph tail was separated from the following intact table row");
        for(std::size_t page=0;page<balanced.pages.size();++page)
            for(const auto& line:balanced.pages[page].lines) {
                const auto hit=hit_test(balanced,page,line.carets.front().x,line.top+line.height/2);
                require(hit.at.paragraph==1 && hit.at.byte_offset==line.first,"Pagination lost caret byte geometry");
            }
        require(selection_boxes(balanced,{{{1,0}},{{1,find_paragraph(*widow->snapshot(),1).text.size()}}}).size()==7,
                "Selection did not follow all paginated lines");
        const auto output=std::filesystem::path(argv[2]); std::filesystem::create_directories(output);
        PageRenderer renderer; renderer.write_pdf(balanced,output/"widow.pdf"); renderer.write_pdf(chained,output/"chain.pdf");
        // Word uses the same authored lines/flags on a more ordinary physical
        // page: six 15pt lines, 15pt margins and 11pt Liberation Serif text.
        auto reference=[&](const char* name,DocumentCheckpoint checkpoint) {
            Document document(checkpoint);
            document.edit("Physical Word reference",[](Edit& edit) {
                edit.set_page({9000,2400,300,300,300,300});
                for(const auto& paragraph:edit.state().paragraphs) {
                    auto style=paragraph->style; style.layout.line_spacing={LineSpacingRule::exact,300}; edit.set_style(paragraph->id,style);
                }
            });
            renderer.write_pdf(layout_document(document.snapshot(),fonts),output/(std::string("word-")+name+".pdf"));
        };
        reference("widow",widow->checkpoint()); reference("orphan",orphan->checkpoint());
        reference("keep-lines",kept->checkpoint()); reference("chain",chain_checkpoint);
        reference("explicit-break",chain->checkpoint()); reference("oversized-lines",oversized->checkpoint());
        reference("oversized-chain",tail->checkpoint());
        std::cout<<"PASS widow/orphan, keep-lines/chains, explicit breaks, oversized progress, table boundary and caret/selection/PDF\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
