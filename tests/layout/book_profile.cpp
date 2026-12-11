// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include <turjan/render.h>
#include <turjan/text_editor.h>
#include <algorithm>
#include <iostream>
using namespace turjan;
namespace {
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
std::string ink(const LineBox& line) {std::string result;for(const auto& r:line.runs) result+=r.shaped.text;return result;}
// ID-independent physical geometry is stable through repeated standard DOCX saves.
void same_geometry(const LayoutResult& a,const LayoutResult& b) {
    require(a.pages.size()==b.pages.size(),"Book page count changed after save");
    for(std::size_t p=0;p<a.pages.size();++p) {
        require(a.pages[p].lines.size()==b.pages[p].lines.size(),"Book line count changed after save");
        for(std::size_t n=0;n<a.pages[p].lines.size();++n) {
            const auto& x=a.pages[p].lines[n];const auto& y=b.pages[p].lines[n];
            require(ink(x)==ink(y) && x.left==y.left && x.top==y.top && x.height==y.height && x.width==y.width && x.baseline==y.baseline && x.page_break_after==y.page_break_after,"Book source geometry changed after save");
        }
    }
}
}
// Independent small book: physical page breaks, three section formats, generated
// footer fields, editable legacy frame and immutable rotated image resources.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply explicit synthetic input/output paths");
        auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(argv[1])).checkpoint);
        const auto initial=document->snapshot();
        require(initial->final_section && initial->final_section->page_start==10,"Final section restart was lost");
        require(std::count_if(initial->paragraphs.begin(),initial->paragraphs.end(),[](const auto& p) {return bool(p->section_end);})==2,"Section boundaries were flattened");
        require(std::count_if(initial->stories.begin(),initial->stories.end(),[](const auto& s) {return s.kind==StoryKind::footer;})==3,"Footer variants were flattened");
        typelior::FontCatalog fonts(true);fonts.ensure_document(initial);
        const auto layout=layout_document(initial,fonts.bindings());
        require(initial->mirror_margins,"Facing-page policy was lost");
        const auto first=std::find_if(layout.pages[0].lines.begin(),layout.pages[0].lines.end(),[](const auto& line) {return line.paragraph==1;});
        const auto second=std::find_if(layout.pages[1].lines.begin(),layout.pages[1].lines.end(),[](const auto& line) {return line.paragraph==1;});
        require(first!=layout.pages[0].lines.end() && second!=layout.pages[1].lines.end() && second->left-first->left==113,"Even-page inside/outside margins were not mirrored");
        require(layout.pages.size()==5 && layout.issues.empty(),"Hard breaks/sections introduced spurious blank pages");
        const std::vector<std::string> expected{"","One 2","Two 3","Two 10","Two 11"};
        bool frame=false,picture=false;
        for(std::size_t p=0;p<layout.pages.size();++p) {
            std::string footer;
            for(const auto& line:layout.pages[p].lines) {
                const auto kind=find_story(*initial,line.story).kind;
                if(kind==StoryKind::footer) footer+=ink(line);
                if(kind==StoryKind::text_box) {
                    frame=true;require(p==2 && ink(line)=="Editable legacy frame" && line.horizontal_clip && line.vertical_clip,"Frame repeated, clipped or lost content");
                    require(hit_test(layout,p,line.left+1,line.top+line.height/2).at.paragraph==line.paragraph,"Body stole text-frame hit");
                }
                for(const auto& image:line.images) {picture=true;require(image.rotation==1350000 && image.pixels->width()==2,"Rotated source image changed");}
            }
            require(footer==expected[p],"Footer used stale cache or wrong section/page");
        }
        require(frame && picture && layout.pages[2].frames.size()==1,"Frame/picture ink missing");
        Document trailing;
        trailing.edit("Trailing hard break",[&](Edit& edit) {edit.set_page(initial->page);edit.insert({1,0},"Before\f");edit.append_paragraph("After");});
        fonts.ensure_document(trailing.snapshot());const auto broken=layout_document(trailing.snapshot(),fonts.bindings());
        require(broken.pages.size()==2,"Trailing hard break added a blank page");
        const auto after=std::find_if(broken.pages[1].lines.begin(),broken.pages[1].lines.end(),[](const auto& line) {return line.paragraph!=1;});
        require(after!=broken.pages[1].lines.end() && after->top==initial->page.margin_top,"Trailing hard break inserted an extra empty line");
        const auto marker=std::find_if(broken.pages[1].lines.begin(),broken.pages[1].lines.end(),[](const auto& line) {return line.paragraph==1;});
        require(marker!=broken.pages[1].lines.end() && marker->height==0 && caret_rectangle(*marker,0).height>0,"Hard-break end caret became invisible");
        const auto boundary=*std::find_if(initial->paragraphs.begin(),initial->paragraphs.end(),[](const auto& p) {return bool(p->section_end);});
        ParagraphId tail=0;document->edit("Split section boundary",[&](Edit& edit) {tail=edit.split_paragraph({boundary->id,2});});
        require(!find_paragraph(*document->snapshot(),boundary->id).section_end && find_paragraph(*document->snapshot(),tail).section_end==boundary->section_end,"Split duplicated/lost section properties");
        document->undo();require(document->snapshot()->paragraphs==initial->paragraphs,"Section split Undo changed source");
        const auto footer=initial->final_section->footer;const auto fp=find_story(*initial,footer).blocks.front().id;
        TextEditor editor(document);editor.select({{{fp,0}},{{fp,0}}});editor.select_all();editor.insert("Edited footer");
        require(find_paragraph(*document->snapshot(),fp).text=="Edited footer" && find_paragraph(*document->snapshot(),1).text==find_paragraph(*initial,1).text,"Footer editing escaped its story");
        document->undo();require(document->snapshot()->fields.size()==initial->fields.size(),"Footer Undo lost page field");
        const auto bytes=typelior::encode_checkpoint(document->checkpoint());
        require(typelior::encode_checkpoint(typelior::decode_checkpoint(bytes))==bytes,"Book recovery changed section/frame appearance");
        for(int cycle=0;cycle<2;++cycle) {
            const auto saved=export_docx(document->snapshot());
            document=std::make_shared<Document>(import_docx(saved.bytes).checkpoint);fonts.ensure_document(document->snapshot());
            same_geometry(layout,layout_document(document->snapshot(),fonts.bindings()));
        }
        std::filesystem::create_directories(argv[2]);PageRenderer renderer;renderer.write_pdf(layout,std::filesystem::path(argv[2])/"book.pdf");
        std::cout<<"PASS section/footer/break/frame model, layout, edits, Undo, recovery and two strict saves\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
