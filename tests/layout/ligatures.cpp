// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <turjan/render.h>
#include <turjan/docx.h>
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace turjan;
namespace {
void require(bool v,const char* message) {if(!v)throw std::runtime_error(message);}
FontFace font(const char* path) {std::ifstream in(path,std::ios::binary);return FontFace(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(in),{}});}
}
// A renamed generated GSUB fixture independently discriminates all four feature
// bits. The unchanged production font is a no-feature fallback control.
int main(int argc,char** argv) {
    try {
        require(argc==4,"Supply fixture font, original font and output directory");const auto face=font(argv[1]),ordinary=font(argv[2]);
        for(unsigned mask=0;mask<16;++mask) {
            RunProperties p;p.ligatures=static_cast<LigatureMode>(mask);
            const auto shaped=shape_run(face,"fi fl ff st",240,p);
            require(shaped.text=="fi fl ff st" && shaped.glyphs.size()==11-std::popcount(mask),"OpenType feature mask selected wrong ligatures");
            p.tracking=20;require(shape_run(face,"fi fl ff st",240,p).glyphs.size()==11,"Tracking did not suppress optional ligatures");
        }
        RunProperties none;none.ligatures=LigatureMode::none;RunProperties standard;standard.ligatures=LigatureMode::standard_contextual;
        require(shape_run(ordinary,"fi fl",240,none).glyphs==shape_run(ordinary,"fi fl",240,standard).glyphs,"Unsupported font feature manufactured glyphs");
        require(shape_run(face,"e\xcc\x81",240,none).graphemes==std::vector<std::size_t>{0,3},"Optional ligature policy broke combining graphemes");
        Document d;d.edit("Ligature layout",[](Edit& e) {
            auto page=e.state().page;page.width=3500;page.margin_left=page.margin_right=300;e.set_page(page);
            for(unsigned mask:{0u,1u,3u,15u}) {
                const auto id=mask ? e.append_paragraph("office affinity fi fl ff st fi fl ff st") : 1;
                if(!mask)e.insert({1,0},"office affinity fi fl ff st fi fl ff st");
                auto s=find_paragraph(e.state(),id).style;s.character.family="Fixture";s.character.size=400;s.character.ligatures=static_cast<LigatureMode>(mask);e.set_style(id,s);
            }
        });
        const std::vector<FontBinding> fonts{{"Fixture",false,false,{face}}};const auto layout=layout_document(d.snapshot(),fonts);require(layout.issues.empty(),"Ligature layout overflowed");
        for(const auto& p:d.snapshot()->paragraphs) {
            std::set<std::size_t> stops;
            for(std::size_t page=0;page<layout.pages.size();++page) for(const auto& line:layout.pages[page].lines) if(line.paragraph==p->id)
                for(const auto& stop:line.carets) {stops.insert(stop.byte_offset);const auto hit=hit_test(layout,page,stop.x,line.top+line.height/2);require(hit.at.paragraph==p->id,"Ligature caret hit crossed paragraphs");}
            for(auto at:grapheme_boundaries(p->text))require(stops.contains(at),"Ligature lost an internal logical caret");
            require(!selection_boxes(layout,{{{p->id,0}},{{p->id,p->text.size()}}}).empty(),"Ligature selection has no geometry");
        }
        const auto encoded=export_docx(d.snapshot());Document reopened(import_docx(encoded.bytes).checkpoint);const auto again=layout_document(reopened.snapshot(),fonts);
        require(again.pages.size()==layout.pages.size(),"Ligature DOCX reopen changed page count");
        for(std::size_t page=0;page<layout.pages.size();++page) {
            const auto& a=layout.pages[page].lines;const auto& b=again.pages[page].lines;require(a.size()==b.size(),"Ligature reopen changed wrapping");
            for(std::size_t i=0;i<a.size();++i)require(a[i].first==b[i].first && a[i].last==b[i].last && a[i].width==b[i].width && a[i].baseline==b[i].baseline,"Ligature reopen changed line geometry");
        }
        const std::filesystem::path folder=argv[3];std::filesystem::create_directories(folder);PageRenderer renderer;renderer.write_pdf(layout,folder/"ligatures.pdf");
        std::cout<<"PASS ligatures: 16 GSUB masks, tracking, absent features, grapheme/caret/hit/selection, strict DOCX and PDF\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
