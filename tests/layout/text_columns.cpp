// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include <turjan/render.h>
#include <turjan/text_editor.h>
#include <algorithm>
#include <cmath>
#include <iostream>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Reallocated source IDs do not affect retained page/line/border placement.
void same(const LayoutResult& a,const LayoutResult& b) {
    require(a.pages.size()==b.pages.size(),"Column roundtrip changed physical pages");
    for(std::size_t p=0;p<a.pages.size();++p) {
        require(a.pages[p].borders==b.pages[p].borders && a.pages[p].lines.size()==b.pages[p].lines.size(),"Column border/line inventory changed");
        for(std::size_t n=0;n<a.pages[p].lines.size();++n) {
            const auto& x=a.pages[p].lines[n];const auto& y=b.pages[p].lines[n];
            require(x.left==y.left && x.top==y.top && x.width==y.width && x.baseline==y.baseline,"Column placement changed after save");
        }
    }
}
}
// Synthetic source exercises ordinary flow, final-page balancing, physical page
// breaks, canonical column edits/history, recovery and standard DOCX export.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply explicit column fixture and output paths");
        auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(argv[1])).checkpoint);
        typelior::FontCatalog fonts(true);fonts.ensure_document(document->snapshot());
        const auto initial=document->snapshot();const auto layout=layout_document(initial,fonts.bindings());
        require(layout.pages.size()==1 && layout.issues.empty(),"Equal columns did not fit one physical page");
        const auto& page=layout.pages.front();require(page.borders.size()==1,"Column separator is missing");
        const auto& source=initial->page;const auto width=(double(source.width)-source.margin_left-source.margin_right-source.columns.gap)/2;
        const auto second=source.margin_left+width+source.columns.gap;
        double left_bottom=0,right_bottom=0,height=0;
        for(const auto& line:page.lines) {
            height=std::max(height,line.height);
            (line.left<second-1 ? left_bottom : right_bottom)=std::max(line.left<second-1 ? left_bottom : right_bottom,line.top+line.height);
        }
        require(right_bottom>source.margin_top && left_bottom>right_bottom+height,"Ordinary end-of-document columns were incorrectly balanced");
        require(page.borders.front().y2==std::max(left_bottom,right_bottom) && page.borders.front().style.width==15,"Column rule did not follow occupied flow height and standard thickness");
        auto balanced=std::make_shared<Document>(import_docx(typelior::read_docx_file(std::filesystem::path(argv[1]).parent_path()/"balanced.docx")).checkpoint);
        require(balanced->snapshot()->final_section && balanced->snapshot()->final_section->start==SectionProperties::Start::continuous,"Continuous tail section was lost");
        const auto balanced_layout=layout_document(balanced->snapshot(),fonts.bindings());double balanced_left=0,balanced_right=0;
        for(const auto& line:balanced_layout.pages.front().lines) {
            auto& bottom=line.text_column ? balanced_right : balanced_left;bottom=std::max(bottom,line.top+line.height);
        }
        require(std::abs(balanced_left-balanced_right)<=height+1,"Explicit continuous tail did not balance columns");
        for(int cycle=0;cycle<3;++cycle) {
            balanced=std::make_shared<Document>(import_docx(export_docx(balanced->snapshot()).bytes).checkpoint);
            same(balanced_layout,layout_document(balanced->snapshot(),fonts.bindings()));
        }
        const auto right=std::find_if(page.lines.begin(),page.lines.end(),[&](const auto& line) {return line.left>=second-1;});
        const auto hit=hit_test(layout,0,right->carets.front().x+1,right->top+right->height/2);
        require(hit.at.paragraph==right->paragraph,"Second-column hit used first-column source");
        const auto& first_paragraph=*initial->paragraphs.front();const auto& last_paragraph=*initial->paragraphs.back();
        const auto boxes=selection_boxes(layout,{{{first_paragraph.id,0}},{{last_paragraph.id,last_paragraph.text.size()}}});
        require(std::any_of(boxes.begin(),boxes.end(),[&](const auto& box) {return box.x<second-1;}) &&
            std::any_of(boxes.begin(),boxes.end(),[&](const auto& box) {return box.x>=second-1;}),"Selection paint omitted a text column");
        TextEditor editor(document);editor.select_document();editor.insert("Replacement");document->undo();
        require(document->snapshot()->paragraphs==initial->paragraphs && document->snapshot()->page==initial->page,"Column replacement Undo lost source or setup");
        document->edit("Column count change",[](Edit& edit) {auto page=edit.state().page;page.columns.count=3;edit.set_page(page);});
        require(layout_document(document->snapshot(),fonts.bindings()).pages.front().borders.size()==2,"Three-column separator layout missing");document->undo();
        document->edit("Physical page before",[&](Edit& edit) {auto style=find_paragraph(edit.state(),right->paragraph).style;style.layout.page_break_before=true;edit.set_style(right->paragraph,style);});
        require(layout_document(document->snapshot(),fonts.bindings()).pages.size()==2,"Page-before broke only a column");document->undo();
        document->edit("Hard physical break",[&](Edit& edit) {edit.insert({right->paragraph,0},"\f");});
        require(layout_document(document->snapshot(),fonts.bindings()).pages.size()==2,"Hard page break advanced only one column");document->undo();
        const auto recovery=typelior::encode_checkpoint(document->checkpoint());
        require(typelior::encode_checkpoint(typelior::decode_checkpoint(recovery))==recovery,"Column recovery changed metadata");
        for(int cycle=0;cycle<3;++cycle) {
            document=std::make_shared<Document>(import_docx(export_docx(document->snapshot()).bytes).checkpoint);
            require(document->snapshot()->page==initial->page,"DOCX lost authored column/page properties");same(layout,layout_document(document->snapshot(),fonts.bindings()));
        }
        document->edit("Multiple physical pages",[](Edit& edit) {for(int i=0;i<180;++i) edit.append_paragraph("Independent continued paragraph");});
        const auto continued=layout_document(document->snapshot(),fonts.bindings());
        require(continued.pages.size()>1 && continued.issues.empty(),"Column overflow did not continue on physical pages");
        Document inactive;
        inactive.edit("Inactive single-column gap",[](Edit& edit) {auto page=edit.state().page;page.columns.gap=500;edit.set_page(page);edit.insert({1,0},"Ordinary body");});
        auto checkpoint=inactive.checkpoint();auto state=std::make_shared<DocumentState>(*checkpoint.state);
        SectionProperties section;section.page=state->page;section.page.columns.gap=1700;state->final_section=section;checkpoint.state=state;
        Document sections(checkpoint);fonts.ensure_document(sections.snapshot());
        require(layout_document(sections.snapshot(),fonts.bindings()).pages.size()==1,"Inactive column gap incorrectly changed single-column flow");
        Document kept;
        kept.edit("Feasible keep at full height",[](Edit& edit) {
            auto page=edit.state().page;page.columns.count=2;edit.set_page(page);
            ParagraphStyle style;style.layout.keep_lines=true;style.layout.space_after=0;edit.set_style(1,style);
            for(int i=0;i<12;++i) edit.insert({1,find_paragraph(edit.state(),1).text.size()},i ? "\nKept line" : "Kept line");
        });
        auto kept_checkpoint=kept.checkpoint();auto kept_state=std::make_shared<DocumentState>(*kept_checkpoint.state);SectionProperties kept_section;kept_section.page=kept_state->page;kept_section.start=SectionProperties::Start::continuous;kept_state->final_section=kept_section;kept_checkpoint.state=kept_state;Document balanced_kept(kept_checkpoint);
        fonts.ensure_document(balanced_kept.snapshot());const auto kept_layout=layout_document(balanced_kept.snapshot(),fonts.bindings());
        require(std::all_of(kept_layout.pages.front().lines.begin(),kept_layout.pages.front().lines.end(),[](const auto& line) {return line.text_column==0;}),"Balancing relaxed a feasible keep-lines constraint");
        Document widows;
        widows.edit("Feasible widow control",[](Edit& edit) {auto page=edit.state().page;page.columns.count=2;edit.set_page(page);ParagraphStyle style;style.layout.widow_control=true;edit.set_style(1,style);edit.insert({1,0},"One\nTwo\nThree");});
        auto widow_checkpoint=widows.checkpoint();auto widow_state=std::make_shared<DocumentState>(*widow_checkpoint.state);SectionProperties widow_section;widow_section.page=widow_state->page;widow_section.start=SectionProperties::Start::continuous;widow_state->final_section=widow_section;widow_checkpoint.state=widow_state;Document balanced_widows(widow_checkpoint);
        fonts.ensure_document(balanced_widows.snapshot());const auto widow_layout=layout_document(balanced_widows.snapshot(),fonts.bindings());
        require(std::all_of(widow_layout.pages.front().lines.begin(),widow_layout.pages.front().lines.end(),[](const auto& line) {return line.text_column==0;}),"Balancing created an avoidable one-line widow");
        std::filesystem::create_directories(argv[2]);PageRenderer renderer;renderer.write_pdf(layout,std::filesystem::path(argv[2])/"columns.pdf");
        std::cout<<"PASS equal columns, balanced final page, separator, hit/history, physical breaks, recovery and strict saves\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
