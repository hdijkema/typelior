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
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
std::string ink(const LineBox& line) {std::string result;for(const auto& run:line.runs) result+=run.shaped.text;return result;}
// Compare complete retained line placement without relying on reallocated IDs.
void same_geometry(const LayoutResult& a,const LayoutResult& b) {
    require(a.pages.size()==b.pages.size(),"Structured report page count changed");
    for(std::size_t p=0;p<a.pages.size();++p) {
        require(a.pages[p].lines.size()==b.pages[p].lines.size(),"Structured report line count changed");
        for(std::size_t n=0;n<a.pages[p].lines.size();++n) {
            const auto& x=a.pages[p].lines[n];const auto& y=b.pages[p].lines[n];
            require(ink(x)==ink(y) && x.left==y.left && x.top==y.top && x.width==y.width && x.height==y.height && x.baseline==y.baseline,"Structured report geometry changed");
        }
    }
}
}
// Independent small report qualifies continuous sections, local controls,
// conditional table appearance, spanning index fields and field pagination.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply explicit synthetic input/output paths");
        auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(argv[1])).checkpoint);
        const auto initial=document->snapshot();typelior::FontCatalog fonts(true);fonts.ensure_document(initial);
        require(initial->indexes.size()==1 && initial->tables.size()==1,"Index/table structure was lost");
        require(std::count_if(initial->fields.begin(),initial->fields.end(),[](const auto& f) {return f.control.has_value();})==3,"Scalar controls were flattened");
        const auto& table=initial->tables.front();const auto& first=find_story(*initial,table.cells[0]);
        require(first.control && first.control->name=="Cell category" && first.shading.background==0x204060,"Wrapped cell metadata or conditional fill lost");
        require(find_story(*initial,table.cells[1]).shading.background==0xffdd00,"Direct cell fill did not override table condition");
        require(find_story(*initial,table.cells[2]).shading.background==0xc0d0e0,"First body band was not materialized");
        const auto& cell_text=find_paragraph(*initial,first.blocks.front().id);
        require(cell_text.style.character.bold && cell_text.style.character.color==0xffffff,"Conditional header font was lost");
        const auto layout=layout_document(initial,fonts.bindings());require(layout.pages.size()==3 && layout.issues.empty(),"Continuous sections created spurious pages or overflow");
        const auto date=std::find_if(initial->fields.begin(),initial->fields.end(),[](const auto& f) {return f.date.has_value();});
        std::size_t date_lines=0;for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==date->at.position.paragraph) {
            ++date_lines;require(line.first==0 && line.last==note_reference_character.size() && line.carets.size()==2,"Wrapped date exposed virtual source offsets");
        }
        require(date_lines>1,"Date cache did not wrap in a narrow cell");
        const auto dropdown=std::find_if(initial->fields.begin(),initial->fields.end(),[](const auto& f) {return f.control && f.control->kind==ControlKind::dropdown;});
        document->edit("Choose local value",[&](Edit& edit) {edit.set_control_value(dropdown->id,"Final");});
        require(document->snapshot()->paragraphs==initial->paragraphs && document->snapshot()->fields.size()==initial->fields.size(),"Control value replacement deleted its source slot");
        document->undo();
        try {document->edit("Invalid local choice",[&](Edit& edit) {edit.set_control_value(dropdown->id,"Absent");});throw std::runtime_error("Invalid dropdown choice accepted");}catch(const std::invalid_argument&) {}
        try {document->edit("Invalid calendar date",[&](Edit& edit) {edit.set_control_value(date->id,"Invalid","2026-02-30T00:00:00Z");});throw std::runtime_error("Invalid date accepted");}catch(const std::invalid_argument&) {}
        document->edit("Valid leap day",[&](Edit& edit) {edit.set_control_value(date->id,"29-02-2028","2028-02-29T00:00:00Z");});document->undo();
        require(document->snapshot()->paragraphs==initial->paragraphs,"Control value Undo changed source text");
        for(std::size_t p=0;p<layout.pages.size();++p) {
            std::string header;
            for(const auto& line:layout.pages[p].lines) if(find_story(*initial,line.story).kind==StoryKind::header) header+=ink(line);
            require(header==(p==0 ? "Cover header" : "Body header"),"Physical page used the wrong section header");
        }
        const auto reference=std::find_if(initial->fields.begin(),initial->fields.end(),[](const auto& f) {return f.kind==FieldKind::bookmark_page;});
        require(reference!=initial->fields.end() && reference->cached=="999","Page-reference source cache was rewritten");
        bool projected=false;
        for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==reference->at.position.paragraph && ink(line).find("Contents entry 3")!=std::string::npos) projected=true;
        require(projected,"Page-reference field used stale source cache");
        document->edit("Move referenced heading",[&](Edit& edit) {
            const auto bookmark=std::find_if(edit.state().bookmarks.begin(),edit.state().bookmarks.end(),[&](const auto& b) {return b.id==reference->target;});
            edit.insert({bookmark->range.first.position.paragraph,0},"Extra page\f");
        });
        const auto moved=layout_document(document->snapshot(),fonts.bindings());require(moved.pages.size()==4,"Reference edit did not add its page");
        projected=false;for(const auto& page:moved.pages) for(const auto& line:page.lines) if(line.paragraph==reference->at.position.paragraph && ink(line).find("Contents entry 4")!=std::string::npos) projected=true;
        require(projected,"Page reference did not update after target edit");document->undo();
        require(document->snapshot()->paragraphs==initial->paragraphs,"Reference edit Undo changed source");
        TextEditor replace(document);replace.select_document();replace.insert("Whole replacement");
        require(document->snapshot()->indexes.empty() && document->snapshot()->tables.empty(),"Whole-document replacement left body index/table ownership");
        document->undo();require(document->snapshot()->paragraphs==initial->paragraphs && document->snapshot()->fields.size()==initial->fields.size() && document->snapshot()->indexes.size()==1,"Whole-document replacement Undo lost source fields/index");
        Document breaks;
        breaks.edit("Adjacent page constraints",[](Edit& edit) {
            edit.insert({1,0},"Before\f");const auto next=edit.append_paragraph("After");
            ParagraphStyle style;style.layout.page_break_before=true;edit.set_style(next,style);
        });
        fonts.ensure_document(breaks.snapshot());require(layout_document(breaks.snapshot(),fonts.bindings()).pages.size()==2,"Page-break-before added a blank page after a hard break");
        Document numbered;
        numbered.edit("Zero hanging heading",[](Edit& edit) {
            edit.insert({1,0},"Numbered heading");ParagraphStyle style;style.layout.tabs={720};edit.set_style(1,style);
            edit.set_paragraph_list(1,edit.add_list(ListKind::decimal));
        });
        fonts.ensure_document(numbered.snapshot());const auto numbered_layout=layout_document(numbered.snapshot(),fonts.bindings());
        const auto& heading=numbered_layout.pages.front().lines.front();
        require(numbered_layout.issues.empty() && heading.carets.front().x>heading.runs.front().x,"Zero-hanging number overlaps heading text");
        Document legacy;
        legacy.edit("Legacy header reservation",[](Edit& edit) {
            edit.insert({1,0},"Body");const auto header=edit.ensure_header(240);
            const auto text=find_story(edit.state(),header).blocks.front().id;edit.insert({text,0},"One\nTwo\nThree\nFour\nFive\nSix\nSeven");
        });
        fonts.ensure_document(legacy.snapshot());const auto legacy_layout=layout_document(legacy.snapshot(),fonts.bindings());
        auto legacy_checkpoint=legacy.checkpoint();auto legacy_state=std::make_shared<DocumentState>(*legacy_checkpoint.state);
        SectionProperties section;section.page=legacy_state->page;legacy_state->final_section=section;legacy_checkpoint.state=legacy_state;
        Document with_section(legacy_checkpoint);same_geometry(legacy_layout,layout_document(with_section.snapshot(),fonts.bindings()));
        const auto bytes=typelior::encode_checkpoint(document->checkpoint());
        require(typelior::encode_checkpoint(typelior::decode_checkpoint(bytes))==bytes,"Structured report recovery changed metadata");
        for(int cycle=0;cycle<3;++cycle) {
            document=std::make_shared<Document>(import_docx(export_docx(document->snapshot()).bytes).checkpoint);fonts.ensure_document(document->snapshot());
            require(document->snapshot()->indexes.size()==1,"Contents index was lost or duplicated");same_geometry(layout,layout_document(document->snapshot(),fonts.bindings()));
        }
        std::filesystem::create_directories(argv[2]);PageRenderer renderer;renderer.write_pdf(layout,std::filesystem::path(argv[2])/"structured.pdf");
        std::cout<<"PASS section headers/continuous flow, local controls, conditional table, index, page references, history/recovery and strict saves\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
