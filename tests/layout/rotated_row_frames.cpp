// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <turjan/docx.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
const std::string passage="Alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu nu xi omicron pi rho sigma tau upsilon phi chi psi omega";
// The horizontal peer determines height. Rotated content must then use that
// complete frame rather than the provisional intrinsic height measured earlier.
void check(const std::string& name,const FontFace& font,const std::filesystem::path& output) {
    Document document; ObjectId table=0; StoryId rotated=0;
    document.edit("Rotated row reference",[&](Edit& edit) {
        edit.set_page({7200,10000,480,480,480,480});
        edit.insert({1,0},"Before");
        StoryId parent=body_story;
        if(name=="nested-peer") {
            const auto outer=edit.insert_table(body_story,1,1,1);
            parent=find_table(edit.state(),outer).cells.front();
        }
        table=edit.insert_table(parent,1,1,2);
        edit.set_table_column_widths(table,{name=="tall-peer" ? 1200 : 2400,2400});
        const auto cells=find_table(edit.state(),table).cells;
        rotated=cells.front();
        edit.set_cell_text_direction(rotated,name=="counterclockwise-peer" ? CellTextDirection::counterclockwise : CellTextDirection::clockwise);
        const auto p=find_story(edit.state(),rotated).blocks.front().id;
        edit.insert({p,0},name=="short-peer" ? "Alpha beta" : name=="break-peer" ? "Alpha beta\ngamma delta" : passage);
        if(name=="paragraphs-peer") edit.append_paragraph(rotated,"Second paragraph");
        const auto peer=find_story(edit.state(),cells[1]).blocks.front().id;
        std::string peer_text="Peer";
        for(int i=1;i<(name=="tall-peer" ? 19 : 7);++i) peer_text+="\nLine";
        edit.insert({peer,0},peer_text+"\nLast");
        // Model the required Word tail explicitly, so this fixture tests frame
        // preservation rather than the separately reported cell-tail insertion.
        if(parent!=body_story) edit.append_paragraph(parent,"");
        edit.append_paragraph("Tail");
        for(const auto& paragraph:edit.state().paragraphs) {
            auto style=paragraph->style; style.layout.line_spacing={LineSpacingRule::exact,300};
            style.layout.space_after=0; edit.set_style(paragraph->id,style);
        }
    });
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{font}}};
    const auto layout=layout_document(document.snapshot(),fonts);
    require(layout.pages.size()==1 && layout.issues.empty(),"Peer-height fixture overflowed");
    const auto& page=layout.pages[0];
    const auto cell=std::find_if(page.cells.begin(),page.cells.end(),[&](const auto& value) { return value.story==rotated; });
    require(cell!=page.cells.end(),"Rotated cell geometry missing");
    const auto margins=cell_margins(find_table(*layout.document,table),find_story(*layout.document,rotated));
    const auto inline_extent=cell->height-margins.top-margins.bottom;
    std::size_t count=0;
    for(const auto& line:page.lines) if(line.story==rotated) {
        require(std::abs(line.rotation.width-inline_extent)<.001,"Rotated paragraph did not use resolved peer row height");
        require(std::abs(line.rotation.height-(cell->width-margins.left-margins.right))<.001,
            "Rotated paragraph did not use the full cell cross-axis frame");
        ++count;
    }
    require(count>0,"Rotated frame has no text");
    const auto fitted=table_content_widths(*layout.document,table,6240,fonts);
    require(fitted[0]==static_cast<Twips>(count*300+margins.left+margins.right),
        "Auto-fit did not measure the resolved rotated columns");
    PageRenderer renderer; renderer.write_pdf(layout,output/(name+".pdf"));
    const auto saved=export_docx(document.snapshot());
    std::ofstream file(output/(name+".docx"),std::ios::binary);
    file.write(reinterpret_cast<const char*>(saved.bytes.data()),saved.bytes.size());
    require(bool(file),"Cannot save reference input");
    const auto reopened=layout_document(import_docx(saved.bytes).checkpoint.state,fonts);
    require(reopened.pages.size()==layout.pages.size() && reopened.issues.empty(),"DOCX reopen changed rotated flow");
    require(reopened.pages[0].lines.size()==page.lines.size(),"DOCX reopen changed rotated line count");
    for(std::size_t i=0;i<page.lines.size();++i)
        require(reopened.pages[0].lines[i].rotation==page.lines[i].rotation &&
            reopened.pages[0].lines[i].baseline==page.lines[i].baseline,"DOCX reopen changed retained row frames");
    std::cout<<name<<" row="<<cell->height<<" inline="<<inline_extent<<" columns="<<count<<'\n';
}
}
// Generate owned native/DOCX controls; the optional offline verifier consumes
// these artifacts without starting Word or opening user documents.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and explicit output directory");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        const FontFace font(bytes); const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        std::ofstream cases(output/"cases.json"); cases<<'[';
        bool first=true;
        for(const auto name:{"short-peer","long-peer","break-peer","paragraphs-peer","counterclockwise-peer","nested-peer","tall-peer"}) {
            check(name,font,output);
            if(!first) cases<<',';
            first=false;
            cases<<"{\"id\":\""<<name<<"\"}";
        }
        cases<<"]\n";
        std::cout<<"PASS resolved rotated row frames, nested owners and production DOCX reopen\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
