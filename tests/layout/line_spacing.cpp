// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
void close(double a,double b,const char* message) { require(std::abs(a-b)<.00001,message); }
void ppm(const RasterImage& image,const std::filesystem::path& path) {
    std::ofstream file(path,std::ios::binary); file<<"P6\n"<<image.width<<' '<<image.height<<"\n255\n";
    file.write(reinterpret_cast<const char*>(image.rgb.data()),image.rgb.size()); require(bool(file),"Cannot save line-spacing raster");
}
}
// Real pinned-font geometry and production PDFs, including exact clipping/cells.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and explicit output directory");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        FontFace face(bytes); const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{face}}};
        const auto metrics=shape_run(face,"Ag",240);
        const double natural=metrics.ascender-metrics.descender+metrics.line_gap;
        const LineSpacing values[]{{},{LineSpacingRule::multiple,360},{LineSpacingRule::multiple,480},
            {LineSpacingRule::at_least,480},{LineSpacingRule::exact,160},{LineSpacingRule::multiple,300}};
        const char* names[]{"single","one-half","double","at-least","exact","multiple"};
        const double expected[]{natural,natural*1.5,natural*2,480,160,natural*1.25};
        const auto output=std::filesystem::path(argv[2]); std::filesystem::create_directories(output);
        std::ofstream manifest(output/"spacing.json"); manifest<<std::setprecision(15)<<"[\n";
        PageRenderer renderer;
        for(int i=0;i<6;++i) {
            Document document;
            document.edit("Line spacing",[&](Edit& edit) {
                edit.set_page({9000,12000,600,600,600,600}); edit.insert({1,0},"Ag\nAg");
                auto style=find_paragraph(edit.state(),1).style; style.character.size=240; style.layout.line_spacing=values[i]; edit.set_style(1,style);
            });
            const auto layout=layout_document(document.snapshot(),fonts);
            require(layout.issues.empty() && layout.pages.size()==1 && layout.pages[0].lines.size()==2,"Spacing fixture lost soft lines");
            const auto& lines=layout.pages[0].lines;
            close(lines[0].height,expected[i],"Authored rule did not determine line height");
            close(lines[1].baseline-lines[0].baseline,expected[i],"Baseline distance differs from line box");
            require(lines[0].clip_to_line==(i==4),"Exact clipping policy differs from layout");
            const auto boxes=selection_boxes(layout,{{{1,0}},{{1,2}}});
            require(!boxes.empty(),"Line spacing lost selection cells"); close(boxes[0].height,expected[i],"Selection did not use authored line height");
            const auto hit=hit_test(layout,0,lines[1].left,lines[1].top+lines[1].height/2);
            require(hit.line==1 && hit.at.byte_offset==3,"Line spacing hit chose the wrong soft line");
            if(i==4) {
                const auto ink=renderer.ink_bounds(lines[0]);
                require(ink && ink->y>=lines[0].top && ink->y+ink->height<=lines[0].top+lines[0].height+.00001,"Exact ink escaped its vertical clipping box");
            }
            renderer.write_pdf(layout,output/(std::string(names[i])+".pdf"));
            ppm(renderer.rasterize(layout,0,0,0,600,800,96./1440),output/(std::string(names[i])+".ppm"));
            manifest<<(i ? ",\n" : "")<<"  {\"name\":\""<<names[i]<<"\",\"baseline_points\":"<<expected[i]/20<<'}';
        }
        manifest<<"\n]\n"; require(bool(manifest),"Cannot save spacing expectations");
        Document pages;
        pages.edit("Page flow",[](Edit& edit) {
            edit.set_page({6000,3000,300,300,300,300});
            edit.insert({1,0},"Ag\nAg\nAg\nAg\nAg\nAg\nAg\nAg\nAg\nAg\nAg\nAg");
        });
        const auto single_pages=layout_document(pages.snapshot(),fonts).pages.size();
        pages.edit("Double",[](Edit& edit) { auto style=find_paragraph(edit.state(),1).style; style.layout.line_spacing={LineSpacingRule::multiple,480}; edit.set_style(1,style); });
        require(layout_document(pages.snapshot(),fonts).pages.size()>single_pages,"Line spacing did not affect page flow");
        Document table;
        table.edit("Exact cell",[](Edit& edit) {
            const auto id=edit.insert_table(body_story,1,1,1); const auto cell=find_table(edit.state(),id).cells[0];
            const auto paragraph=find_story(edit.state(),cell).blocks[0].id;
            edit.insert({paragraph,0},"Ag\nAg"); auto style=find_paragraph(edit.state(),paragraph).style;
            style.character.size=240; style.layout.line_spacing={LineSpacingRule::exact,160}; edit.set_style(paragraph,style);
        });
        const auto cells=layout_document(table.snapshot(),fonts);
        require(cells.pages[0].cells.size()==1,"Exact-spacing table lost its cell");
        close(cells.pages[0].cells[0].height,216+320,"Cell height did not reuse canonical line spacing");
        renderer.write_pdf(cells,output/"cell.pdf");
        std::cout<<"PASS natural/multiple/minimum/exact line geometry, selection, clipping, page flow and cell output\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
