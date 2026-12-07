// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/docx.h>
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numeric>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
struct Case {
    const char* name;
    Twips percent=6000,indent=0,left=108,right=108;
    TableAlignment alignment=TableAlignment::left;
    bool nested=false;
};
// Measure only the target table, excluding its containing table's cells.
void check_geometry(const LayoutResult& layout,ObjectId id,double left,double width) {
    const auto& cells=layout.pages.at(0).cells;
    std::vector<LayoutCell> target;
    for(const auto& cell:cells) if(cell.table==id) target.push_back(cell);
    require(target.size()==2,"Percentage fixture lost cells");
    require(std::abs(target[0].left-left)<.01,"Percentage table origin changed");
    require(std::abs(target[0].width+target[1].width-width)<.01,"Percentage width used indent or cell margins as basis");
    require(std::abs(target[0].width/width-.4)<.001,"Percentage column proportions changed");
}
}
// Produce matching native PDF and actual engine DOCX from synthetic snapshots.
// Expected widths are independent of engine helpers and retain table indent cases.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply font and artifact directory");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
        const auto folder=std::filesystem::path(argv[2]); std::filesystem::create_directories(folder);
        const Case cases[]{
            {"percent-zero",6000,0,0,0}, {"percent-normal"},
            {"percent-wide",6000,0,300,500}, {"percent-indent",6000,720},
            {"percent-center",6000,0,108,108,TableAlignment::center},
            {"percent-right",6000,0,108,108,TableAlignment::right},
            {"percent-fraction",3332,360}, {"percent-full",10000},
            {"percent-nested",6000,0,108,108,TableAlignment::left,true},
            {"percent-nested-indent",6000,240,108,108,TableAlignment::left,true},
            {"physical-indent",0,720}
        };
        std::ofstream manifest(folder/"geometry.json"),list(folder/"cases.json");
        manifest<<"[\n"; list<<"[\n";
        bool first=true;
        for(const auto& test:cases) {
            Document document; ObjectId id=0;
            document.edit("Synthetic percentage table",[&](Edit& edit) {
                edit.set_page({12000,15000,1000,1000,1000,1000});
                StoryId owner=body_story;
                if(test.nested) {
                    const auto outer=edit.insert_table(body_story,1,1,2);
                    edit.set_table_column_widths(outer,{4000,4000});
                    owner=find_table(edit.state(),outer).cells.front();
                }
                id=edit.insert_table(owner,test.nested ? 0 : 1,1,2);
                edit.set_table_column_widths(id,{2400,3600});
                auto properties=find_table(edit.state(),id).properties;
                properties.relative_width=test.percent; properties.left_indent=test.indent;
                properties.alignment=test.alignment;
                properties.cell_margins.left=test.left; properties.cell_margins.right=test.right;
                edit.set_table_properties(id,properties);
                const auto cells=find_table(edit.state(),id).cells;
                for(std::size_t n=0;n<cells.size();++n)
                    edit.insert({find_story(edit.state(),cells[n]).blocks.front().id,0},n ? "Beta" : "Alpha");
            });
            const auto snapshot=document.snapshot();
            const double parent=test.nested ? 3784 : 10000;
            const double width=test.percent ? parent*test.percent/10000. : 6000;
            double left=test.nested ? 1108 : 1000;
            left+=test.alignment==TableAlignment::center ? (parent-width)/2 :
                  test.alignment==TableAlignment::right ? parent-width : test.indent;
            const auto layout=layout_document(snapshot,fonts);
            require(layout.issues.empty(),"Percentage layout reported an issue");
            check_geometry(layout,id,left,width);
            PageRenderer renderer;
            renderer.write_pdf(layout,folder/(std::string(test.name)+".pdf"));
            const auto exported=export_docx(snapshot);
            require(exported.issues.empty(),"Percentage DOCX export reported loss");
            std::ofstream docx(folder/(std::string(test.name)+".docx"),std::ios::binary);
            docx.write(reinterpret_cast<const char*>(exported.bytes.data()),static_cast<std::streamsize>(exported.bytes.size()));
            const auto imported=import_docx(exported.bytes);
            const auto& tables=imported.checkpoint.state->tables;
            const auto found=std::find_if(tables.begin(),tables.end(),[&](const auto& table) { return table.properties.relative_width==test.percent && table.properties.left_indent==test.indent; });
            require(found!=tables.end(),"DOCX lost percentage/indent properties");
            const auto restored=layout_document(imported.checkpoint.state,fonts);
            // DOCX stores integral twips; proportional rounding is bounded by two twips.
            const auto& cells=restored.pages.at(0).cells;
            double actual=0;
            for(const auto& cell:cells) if(cell.table==found->id) actual+=cell.width;
            require(std::abs(actual-width)<2,"DOCX/native percentage width disagrees");
            if(!first) { manifest<<",\n"; list<<",\n"; } first=false;
            manifest<<"{\"id\":\""<<test.name<<"\",\"left\":"<<left<<",\"width\":"<<width
                    <<",\"alpha_left\":"<<left+test.left<<",\"beta_left\":"<<left+width*.4+test.left<<"}";
            list<<"{\"id\":\""<<test.name<<"\"}";
            // Parent changes remeasure from the full new text extent, never old grid totals.
            if(!test.nested && test.percent) {
                document.edit("Change containing page",[](Edit& edit) { edit.set_page({14000,15000,1000,1000,1000,1000}); });
                const auto grown=layout_document(document.snapshot(),fonts);
                const auto grown_width=12000*test.percent/10000.;
                const double grown_left=1000+(test.alignment==TableAlignment::center ? (12000-grown_width)/2 :
                    test.alignment==TableAlignment::right ? 12000-grown_width : test.indent);
                check_geometry(grown,id,grown_left,grown_width);
                document.undo();
                require(layout_document(document.snapshot(),fonts).pages[0].cells==layout.pages[0].cells,"Percentage Undo lost original geometry");
            }
        }
        manifest<<"\n]\n"; list<<"\n]\n";
        std::cout<<"PASS modern percentage/physical widths, indents, margins, nesting, DOCX and native PDF\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
