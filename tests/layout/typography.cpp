// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
double width(const ShapedRun& run) { double result=0; for(const auto& glyph:run.glyphs) result+=glyph.advance_x; return result; }
void close(double a,double b,const char* message) { require(std::abs(a-b)<.001,message); }
void ppm(const RasterImage& image,const std::filesystem::path& path) {
    std::ofstream file(path,std::ios::binary); file<<"P6\n"<<image.width<<' '<<image.height<<"\n255\n";
    file.write(reinterpret_cast<const char*>(image.rgb.data()),image.rgb.size()); require(bool(file),"Cannot save typography pixels");
}
}
// Test real HB glyphs and canonical line/caret/ink output, not a second shaper.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and explicit output directory");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        FontFace face(bytes); const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{face}}};
        const auto plain=shape_run(face,"AVATAR",240);
        RunProperties scaled; scaled.scale_percent=80;
        const auto narrow=shape_run(face,"AVATAR",240,scaled);
        close(width(narrow),width(plain)*.8,"Horizontal scaling did not scale advances");
        close(narrow.ascender,plain.ascender,"Horizontal scaling changed vertical metrics");
        for(std::size_t i=0;i<plain.glyphs.size();++i) {
            require(narrow.glyphs[i].id==plain.glyphs[i].id,"Scaling substituted glyph IDs");
            close(narrow.glyphs[i].advance_x,plain.glyphs[i].advance_x*.8,"Scaled glyph advance is inconsistent");
        }
        RunProperties tracked; tracked.tracking=20;
        close(width(shape_run(face,"ABC",240,tracked)),width(shape_run(face,"ABC",240))+40,"Tracking did not add between graphemes");
        const auto combined=shape_run(face,"a\xCC\x81" "b",240,tracked);
        close(width(combined),width(shape_run(face,"a\xCC\x81" "b",240))+20,"Tracking split a combining grapheme");
        const auto fi=shape_run(face,"fi",240,tracked);
        require(fi.glyphs.size()==2 && fi.graphemes==std::vector<std::size_t>{0,1,2},"Tracked optional ligature lost independent graphemes");
        tracked.tracking=-4000;
        require(width(shape_run(face,"ABC",240,tracked))>=0,"Extreme condensation reversed text progress");
        RunProperties rtl; rtl.direction=RunDirection::right_to_left; rtl.script="Hebr";
        const auto hebrew=shape_run(face,"\xD7\x90\xD7\x91\xD7\x92",240,rtl);
        rtl.tracking=20;
        const auto tracked_hebrew=shape_run(face,"\xD7\x90\xD7\x91\xD7\x92",240,rtl);
        close(width(tracked_hebrew),width(hebrew)+40,"RTL visual clusters lost tracking");
        require(tracked_hebrew.glyphs.size()==hebrew.glyphs.size(),"RTL tracking changed required shaping");
        for(std::size_t i=0;i<hebrew.glyphs.size();++i)
            require(tracked_hebrew.glyphs[i].id==hebrew.glyphs[i].id,"RTL tracking changed Hebrew glyph IDs");
        RunProperties kern; kern.kerning=false;
        require(width(shape_run(face,"AV",240,kern))>width(shape_run(face,"AV",240))+.1,"Pinned AV pair did not respond to kerning off");
        Document document;
        document.edit("Book typography reference",[](Edit& edit) {
            edit.set_page({9000,12000,600,600,600,600});
            edit.insert({1,0},"Normal AVATAR fi a\xCC\x81" "bc");
            for(int i=1;i<=6;++i) {
                const auto p=edit.append_paragraph("Book typography AVATAR fi a\xCC\x81" "bc");
                auto style=find_paragraph(edit.state(),p).style; style.character.size=240;
                if(i==1) style.character.scale_percent=80;
                if(i==2) style.character.scale_percent=125;
                if(i==3) style.character.tracking=20;
                if(i==4) style.character.tracking=-8;
                if(i==5) style.character.kerning=KerningMode::disabled;
                edit.set_style(p,style);
                if(i==6) { CharacterFormatPatch raised; raised.baseline_raise=80; edit.format_characters(p,5,15,raised); }
            }
        });
        const auto layout=layout_document(document.snapshot(),fonts);
        require(layout.issues.empty() && layout.pages.size()==1,"Book typography fixture failed normal flow");
        const auto& line=layout.pages[0].lines.back(); bool raised=false,normal=false;
        for(const auto& run:line.runs) { raised |= run.baseline_shift== -80; normal |= run.baseline_shift==0; }
        require(raised && normal,"Manual position was not relative to the surrounding baseline");
        for(const auto& item:layout.pages[0].lines) {
            for(const auto& cluster:item.clusters) require(cluster.left<=cluster.right,"Typography reversed cluster geometry");
            const auto boxes=selection_boxes(layout,{{{item.paragraph,item.first}},{{item.paragraph,item.last}}});
            require(!boxes.empty(),"Typography lost selection geometry");
            for(const auto& stop:item.carets) {
                const auto hit=hit_test(layout,0,stop.x,item.top+item.height/2);
                require(hit.at.paragraph==item.paragraph,"Typography hit moved to another paragraph");
            }
        }
        // A paint boundary must retain tracking between neighboring runs.
        Document colored;
        colored.edit("Tracked paint boundary",[](Edit& edit) {
            edit.insert({1,0},"ABCD"); auto style=find_paragraph(edit.state(),1).style;
            style.character.tracking=20; edit.set_style(1,style);
        });
        const auto before=layout_document(colored.snapshot(),fonts);
        colored.edit("Color only",[](Edit& edit) { CharacterFormatPatch color; color.color=0xff0000; edit.format_characters(1,2,4,color); });
        const auto after=layout_document(colored.snapshot(),fonts);
        close(before.pages[0].lines[0].width,after.pages[0].lines[0].width,"Color boundary dropped inter-run tracking");
        // Threshold policy compares nominal size, not scale or screen pixels.
        Document threshold;
        threshold.edit("Kerning threshold",[](Edit& edit) {
            edit.insert({1,0},"AV"); auto style=find_paragraph(edit.state(),1).style;
            style.character.size=240; style.character.kerning=KerningMode::threshold; style.character.kerning_minimum=260; edit.set_style(1,style);
        });
        close(layout_document(threshold.snapshot(),fonts).pages[0].lines[0].width,width(shape_run(face,"AV",240,kern)),"Kerning threshold applied below the nominal size");
        threshold.edit("Enable threshold",[](Edit& edit) { auto style=find_paragraph(edit.state(),1).style; style.character.kerning_minimum=240; edit.set_style(1,style); });
        close(layout_document(threshold.snapshot(),fonts).pages[0].lines[0].width,width(shape_run(face,"AV",240)),"Kerning threshold missed equality");
        Document wrapping;
        wrapping.edit("Wrapping reference",[](Edit& edit) {
            edit.set_page({3400,12000,600,600,600,600});
            edit.insert({1,0},"Book typography has consistent widths and caret positions across several lines.");
        });
        const auto normal_wrap=layout_document(wrapping.snapshot(),fonts);
        wrapping.edit("Wide text",[](Edit& edit) { auto style=find_paragraph(edit.state(),1).style; style.character.scale_percent=200; edit.set_style(1,style); });
        const auto wide_wrap=layout_document(wrapping.snapshot(),fonts);
        require(wide_wrap.pages[0].lines.size()>normal_wrap.pages[0].lines.size(),"Scaled outlines did not affect wrapping");
        for(const auto& item:wide_wrap.pages[0].lines) for(const auto& stop:item.carets) {
            const auto hit=hit_test(wide_wrap,0,stop.x,item.top+item.height/2);
            // Collapsed trailing spaces deliberately share a visual caret.
            const auto& found=wide_wrap.pages[0].lines[hit.line].carets[hit.stop];
            close(found.x,stop.x,"Scaled caret and native hit geometry disagree");
        }
        const auto output=std::filesystem::path(argv[2]); std::filesystem::create_directories(output);
        PageRenderer renderer; renderer.write_pdf(layout,output/"typography.pdf");
        ppm(renderer.rasterize(layout,0,0,0,600,800,96./1440),output/"typography.ppm");
        std::cout<<"PASS actual tracking/scale/position/kerning, Unicode cells, hit geometry and PDF output\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
