// SPDX-License-Identifier: LGPL-3.0-or-later
#include "layout_compare.h"
#include <turjan/layout_session.h>
#include <turjan/text_editor.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
std::shared_ptr<const LayoutResult> ready(LayoutSession& session) {
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!session.result() && session.error().empty() && std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    const auto result=session.result();require(bool(result),"Current layout unavailable");return result;
}
}
// Installed headless consumer: controlled edits must match the independent cold
// paginator, including wrap growth/shrinkage, table tails and general fallbacks.
int main(int argc,char** argv) {
    try {
        require(argc==2,"Supply explicit pinned font");std::ifstream file(argv[1],std::ios::binary);
        std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
        for(const bool pinned:{true,false}) for(const bool table_tail:{false,true}) {
            auto document=std::make_shared<Document>();ParagraphId tail=0,next=0;
            document->edit("Bounded page fixture",[&](Edit& edit) {
                auto page=edit.state().page;page.width=6000;page.height=10000;page.margin_left=page.margin_right=600;edit.set_page(page);
                edit.insert({1,0},"A paragraph with several ordinary words to exercise wrapping and canonical source offsets.");
                tail=edit.append_paragraph("Unchanged tail after the edited paragraph.");next=edit.append_paragraph("Pinned next page.");
                auto style=find_paragraph(edit.state(),next).style;style.layout.page_break_before=pinned;edit.set_style(next,style);
                if(!pinned) for(int n=0;n<45;++n) edit.append_paragraph("Repeated ordinary paragraph keeps cross-page flow observable.");
            });
            TextEditor editor(document);
            if(table_tail) {editor.select({{{tail,0}},{{tail,0}}});editor.insert_table(2,2);}
            LayoutSession session(document,fonts);const auto original=ready(session);
            auto compare=[&] {typelior_test::require_same_layout(*ready(session),layout_document(document->snapshot(),fonts));};
            editor.select({{{1,0}},{{1,0}}});std::size_t initial=0;
            for(const auto& line:original->pages.front().lines) initial+=line.paragraph==1;
            const std::string pattern="word ";
            for(int n=0;n<65;++n) {editor.insert(std::string_view(pattern).substr(std::size_t(n)%5,1),true);require(bool(session.result()),"Safe page-local growth used a worker");compare();}
            std::size_t grown=0;for(const auto& line:session.result()->pages.front().lines) grown+=line.paragraph==1;
            require(grown>initial,"Fixture did not change line count");
            for(int n=0;n<65;++n) {editor.erase_backward();require(bool(session.result()),"Pinned page-local shrink used a worker");compare();}
            require(find_paragraph(*document->snapshot(),1).text==find_paragraph(*original->document,1).text,"Deletion lost original source");
            // Topology and resource changes must invalidate the trusted text path.
            document->edit("Structural change",[](Edit& edit) {edit.append_paragraph("New block");});compare();
            session.set_fonts(fonts);compare();document->undo();compare();document->redo();compare();
        }
        std::cout<<"PASS immediate paragraph/wrap/table-tail edits, exact cold geometry, source, structure/resources/history fallbacks\n";
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
