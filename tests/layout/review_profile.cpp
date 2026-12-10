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
std::string ink(const LineBox& line) {std::string text;for(const auto& run:line.runs) text+=run.shaped.text;return text;}
// Check semantic structure independently from the private acceptance document.
void qualify(const std::filesystem::path& input,const std::filesystem::path& output) {
    const auto imported=import_docx(typelior::read_docx_file(input));auto document=std::make_shared<Document>(imported.checkpoint);
    const auto original=document->snapshot();const auto labels=list_labels(*original);
    const std::vector<std::string> expected{"1.","1.1.","1.2.","2.","2.1."};
    require(labels.size()==expected.size(),"Style-bound heading count changed");
    for(std::size_t i=0;i<labels.size();++i) require(labels[i].second==expected[i],"Hierarchy restart/ancestor value changed");
    document->edit("Cancel inherited chapter number",[&](Edit& edit) {edit.set_paragraph_list(labels.front().first,0);});
    const auto unnumbered=import_docx(export_docx(document->snapshot()).bytes).checkpoint.state;
    const auto heading=std::find_if(unnumbered->paragraphs.begin(),unnumbered->paragraphs.end(),[](const auto& p) {return p->text=="Heading";});
    require(heading!=unnumbered->paragraphs.end() && !(*heading)->list && named_style_list(*unnumbered,(*heading)->style_definition),"DOCX restored explicitly canceled style numbering");document->undo();
    require(original->different_first_header && original->header && original->first_header && original->header!=original->first_header,"Header variants were merged");
    require(original->properties.at("Status")=="Approved" && original->fields.size()==4,"Custom property or typed field was lost");
    require(std::none_of(original->paragraphs.begin(),original->paragraphs.end(),[](const auto& p) {return p->text.find("UNSELECTED_FALLBACK")!=p->text.npos;}),"Alternate content parsed both alternatives");
    const auto expression=std::find_if(original->objects.begin(),original->objects.end(),[](const auto& o) {return o.kind==AnchoredKind::math;});require(expression!=original->objects.end(),"Structured formula missing");
    const auto math_id=expression->id;const auto math_value=*expression->math;
    typelior::FontCatalog fonts(true);fonts.ensure_document(original);
    const auto layout=layout_document(original,fonts.bindings());require(layout.pages.size()>=2 && layout.issues.empty(),"Memo profile failed to paginate");
    bool first=false,page_field=false,rule=false;
    for(std::size_t page=0;page<layout.pages.size();++page) for(const auto& line:layout.pages[page].lines) {
        const auto text=ink(line);if(text.find("FIRST_PAGE")!=text.npos) {require(page==0,"First header repeated on later pages");first=true;}
        if(text.starts_with("Page ")) {require(page>0,"Default header appeared on first page");require(text=="Page "+std::to_string(page+1)+" / "+std::to_string(layout.pages.size()),"Page fields used cached/stale values");page_field=true;}
        if(!line.rules.empty()) {require(line.clusters.size()==1 && line.carets.size()==2,"Math leaked display offsets into source selection");rule=true;}
        if(find_story(*original,line.story).kind==StoryKind::text_box) {
            const auto hit=hit_test(layout,page,line.left+1,line.top+line.height/2);require(hit.at.paragraph==line.paragraph,"Frame hit was stolen by body text");
        }
    }
    require(first && page_field && rule,"First header, dynamic fields or mathematical overbar missing");
    // Native source commands use isolated story ranges; generated values are atoms.
    const auto field=original->fields.front();const auto field_paragraph=field.at.position.paragraph;
    TextEditor editor(document);editor.select({{{field_paragraph,0}},{{field_paragraph,0}}});editor.select_all();
    require(paragraph_story(*original,editor.selection().first.position.paragraph)==paragraph_story(*original,field_paragraph),"Frame Ctrl+A escaped its story");
    editor.select({{field.at.position},{field.at.position}});editor.erase_forward();require(document->snapshot()->fields.size()==3,"Field deletion left an orphan");require(document->undo(),"Field delete is not undoable");
    document->edit("Edit custom metadata",[](Edit& edit) {edit.set_property("Status","Revised");});
    const auto metadata=layout_document(document->snapshot(),fonts.bindings());bool revised=false;
    for(const auto& page:metadata.pages) for(const auto& line:page.lines) revised|=ink(line)=="Revised";
    require(revised,"DOCPROPERTY did not update after metadata edit");document->undo();
    const auto math_anchor=std::find_if(original->bookmarks.begin(),original->bookmarks.end(),[&](const auto& b) {return b.id==expression->anchor;})->range.first.position;
    editor.select({{math_anchor},{math_anchor}});editor.erase_forward();
    require(std::none_of(document->snapshot()->objects.begin(),document->snapshot()->objects.end(),[&](const auto& o) {return o.id==math_id;}) && document->snapshot()->paragraphs.size()==original->paragraphs.size(),"Math deletion consumed an unrelated story");document->undo();
    document->edit("Remove equation attachment",[&](Edit& edit) {edit.remove_anchored_object(math_id);});require(document->snapshot()->stories.size()==original->stories.size(),"Equation removal consumed body/frame stories");document->undo();
    editor.select({{{find_story(*original,body_story).blocks.front().id,0}},{{find_story(*original,body_story).blocks.front().id,0}}});editor.select_all();editor.insert("Replacement body");
    require(document->snapshot()->first_header==original->first_header && document->snapshot()->fields.size()==4 && document->snapshot()->objects.size()==2,"Body replacement damaged independent header frames/fields");document->undo();
    auto changed_math=math_value;changed_math.children.front().text="y=";
    document->edit("Edit structured formula",[&](Edit& edit) {edit.set_math(math_id,changed_math);});document->undo();
    require(*find_object(*document->snapshot(),math_id).math==math_value,"Math Undo lost semantic tree");document->redo();
    require(*find_object(*document->snapshot(),math_id).math==changed_math,"Math Redo lost edited semantics");document->undo();
    const auto checkpoint=typelior::encode_checkpoint(document->checkpoint());auto recovered=typelior::decode_checkpoint(checkpoint);
    require(typelior::encode_checkpoint(recovered)==checkpoint,"Memo recovery changed authored bytes");
    Snapshot state=recovered.state;
    for(int cycle=0;cycle<2;++cycle) {
        const auto bytes=export_docx(state).bytes;state=import_docx(bytes).checkpoint.state;
        require(state->fields.size()==4 && state->properties==original->properties,"DOCX lost field/property ownership");
        const auto roundtrip=layout_document(state,fonts.bindings());require(roundtrip.pages.size()==layout.pages.size(),"Memo pagination changed after save");
        for(std::size_t page=0;page<layout.pages.size();++page) {
            require(roundtrip.pages[page].lines.size()==layout.pages[page].lines.size(),"Memo line count changed after save");
            for(std::size_t i=0;i<layout.pages[page].lines.size();++i) {
                const auto& a=layout.pages[page].lines[i];const auto& b=roundtrip.pages[page].lines[i];
                if(!(a.left==b.left && a.top==b.top && a.width==b.width && a.height==b.height && ink(a)==ink(b))) {
                    std::cerr<<"cycle "<<cycle<<" page "<<page<<" line "<<i<<" geometry "<<a.left<<','<<a.top<<','<<a.width<<','<<a.height<<" -> "<<b.left<<','<<b.top<<','<<b.width<<','<<b.height<<'\n';
                    throw std::runtime_error("Memo ink or geometry changed after save");
                }
            }
        }
    }
    Document chain;ObjectId chain_table=0;
    chain.edit("Linked row paragraphs",[&](Edit& edit) {
        auto page=edit.state().page;page.width=6000;page.height=5000;page.margin_left=page.margin_right=page.margin_top=page.margin_bottom=500;edit.set_page(page);
        std::string padding="Padding";for(int n=0;n<13;++n) padding+="\nPadding";edit.insert({1,0},padding);
        auto style=find_paragraph(edit.state(),1).style;style.layout.line_spacing={LineSpacingRule::exact,240};edit.set_style(1,style);
        chain_table=edit.insert_table(body_story,1,3,2);
        for(const auto& cell:table_cell_extents(find_table(edit.state(),chain_table))) {
            const auto story=table_cell_at(find_table(edit.state(),chain_table),cell.row,cell.column);const auto p=find_story(edit.state(),story).blocks.front().id;
            edit.insert({p,0},"Cell");auto format=find_paragraph(edit.state(),p).style;format.layout.keep_with_next=cell.row<2;edit.set_style(p,format);
        }
    });
    fonts.ensure_document(chain.snapshot());const auto kept=layout_document(chain.snapshot(),fonts.bindings());std::optional<std::size_t> table_page;std::size_t row_count=0;
    for(std::size_t n=0;n<kept.pages.size();++n) for(const auto& row:kept.pages[n].rows) if(row.table==chain_table) {
        if(!table_page) table_page=n;require(*table_page==n,"Authored keep-next row chain split across pages");++row_count;
    }
    require(table_page && *table_page==1 && row_count==3 && !find_table(*chain.snapshot(),chain_table).properties.keep_together,"Row chain was flattened into a persistent table flag");
    std::filesystem::create_directories(output);PageRenderer renderer;renderer.write_pdf(layout,output/"memo.pdf");
}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Supply synthetic package and owned output directory");qualify(argv[1],argv[2]);std::cout<<"PASS hierarchy, page frames, field recomputation, formula atoms, history/recovery and two DOCX cycles\n";}
    catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
