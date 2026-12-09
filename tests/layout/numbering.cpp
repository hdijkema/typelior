// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <turjan/render.h>
#include <turjan/docx.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool v,const char* text) {if(!v) throw std::runtime_error(text);}
}
// Generated marker glyphs share the existing PDF/ink pipeline but never create
// source byte positions. Real wrapping, tables and pages retain those boundaries.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and output directory");
        std::ifstream input(argv[1],std::ios::binary);const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
        Document d;ObjectId numbers=0;ParagraphId cell_paragraph=0;
        d.edit("Numbered flow",[&](Edit& e) {
            numbers=e.add_list(ListKind::decimal,9);const auto bullets=e.add_list(ListKind::bullet);
            auto page=e.state().page;page.width=6000;page.height=5500;page.margin_left=page.margin_right=720;page.margin_top=page.margin_bottom=600;e.set_page(page);
            for(int i=0;i<9;++i) {
                const auto p=i ? e.append_paragraph("A wrapped list item with enough words to reach the next line, retaining logical text positions.") : 1;
                if(!i) e.insert({1,0},"A wrapped list item with enough words to reach the next line, retaining logical text positions.");
                auto style=find_paragraph(e.state(),p).style;style.layout.left_indent=720;style.layout.first_line_indent=-360;e.set_style(p,style);e.set_paragraph_list(p,numbers);
            }
            const auto table=e.insert_table(body_story,e.state().stories.front().blocks.size(),1,1);
            cell_paragraph=find_story(e.state(),find_table(e.state(),table).cells.front()).blocks.front().id;
            e.insert({cell_paragraph,0},"A bullet inside a table");auto style=find_paragraph(e.state(),cell_paragraph).style;style.layout.left_indent=720;style.layout.first_line_indent=-360;e.set_style(cell_paragraph,style);e.set_paragraph_list(cell_paragraph,bullets);
        });
        const auto result=layout_document(d.snapshot(),fonts);require(result.pages.size()>1,"Numbered fixture did not paginate");require(result.issues.empty(),"Ordinary list layout overflowed");
        std::size_t markers=0;bool wrapped=false,cell=false;
        for(std::size_t page=0;page<result.pages.size();++page) for(const auto& line:result.pages[page].lines) {
            const auto& p=find_paragraph(*result.document,line.paragraph);
            for(const auto& run:line.runs) if(run.generated) {
                ++markers;require(line.first==0 && run.x<line.carets.front().x,"Label entered text coordinates");
                const auto hit=hit_test(result,page,run.x,line.top+line.height/2);require(hit.at.paragraph==p.id && hit.at.byte_offset==0,"Label hit did not resolve to first text caret");
                cell|=p.id==cell_paragraph;
            }
            for(const auto& caret:line.carets) require(caret.byte_offset<=p.text.size(),"Generated label leaked byte offsets");
            if(line.first) {wrapped=true;require(std::abs(line.left-result.document->page.margin_left-720)<.001 || line.story!=body_story,"Wrapped text lost hanging indent");}
        }
        require(markers==10 && wrapped && cell,"Missing/duplicated body or cell labels");
        const auto saved=export_docx(d.snapshot());Document reopened(import_docx(saved.bytes).checkpoint);
        const auto again=layout_document(reopened.snapshot(),fonts);require(again.pages.size()==result.pages.size(),"List reopen changed pagination");
        const auto a=list_labels(*d.snapshot()),b=list_labels(*reopened.snapshot());require(a.size()==b.size(),"List reopen lost labels");for(std::size_t i=0;i<a.size();++i)require(a[i].second==b[i].second,"List reopen changed counters");
        const std::filesystem::path folder=argv[2];std::filesystem::create_directories(folder);PageRenderer renderer;renderer.write_pdf(result,folder/"lists.pdf");
        std::cout<<"PASS list layout: wrap/page/cell labels, canonical hit/caret isolation, strict DOCX reimport and PDF\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
