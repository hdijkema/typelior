// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include <turjan/render.h>
#include <fstream>
#include <iostream>
#include <iomanip>

// Explicit test/document rendering tool. It never uses application preferences,
// recovery databases, native clipboard or Word; all outputs go to a fresh folder.
int main(int argc,char** argv) {
    try {
        if(argc!=3 && !(argc==4 && std::string_view(argv[3])=="--edit")) throw std::invalid_argument("Usage: typelior-docx-render INPUT.docx NEW_OUTPUT_DIRECTORY [--edit]");
        const auto output=std::filesystem::path(argv[2]);
        if(std::filesystem::exists(output)) throw std::invalid_argument("Choose a fresh output directory");
        std::cout<<"STAGE import\n"<<std::flush;
        auto imported=turjan::import_docx(typelior::read_docx_file(argv[1]));
        // Optional isolated edit qualification never writes the supplied input.
        // Body/header/note text, image placement and atomic history use the same
        // published graph as the application, not an XML patch or lossy derivative.
        if(argc==4) {
            turjan::Document document(imported.checkpoint);const auto original=document.snapshot();
            document.edit("Qualify complete document editing",[](turjan::Edit& edit) {
                std::vector<turjan::ParagraphId> targets;
                const auto& state=edit.state();
                for(const auto& story:state.stories) if(story.kind==turjan::StoryKind::body || story.kind==turjan::StoryKind::header || story.kind==turjan::StoryKind::footer || story.kind==turjan::StoryKind::text_box || story.kind==turjan::StoryKind::footnote || story.kind==turjan::StoryKind::endnote)
                    for(const auto& block:story.blocks) if(block.kind==turjan::BlockKind::paragraph) {targets.push_back(block.id);break;}
                if(!state.tables.empty()) {
                    const auto& cell=turjan::find_story(state,state.tables.front().cells.front());
                    for(const auto& block:cell.blocks) if(block.kind==turjan::BlockKind::paragraph) {targets.push_back(block.id);break;}
                }
                for(auto id:targets) {
                    const auto end=turjan::find_paragraph(edit.state(),id).text.size();edit.insert({id,end}," [edit]");
                    turjan::CharacterFormatPatch format;format.bold=true;edit.format_characters(id,end,end+7,format);
                }
                const auto objects=edit.state().objects;
                for(const auto& image:objects) if(image.kind==turjan::AnchoredKind::image && image.inline_reference) {
                    auto size=image.geometry;size.width=std::max<turjan::Twips>(1,size.width-20);edit.set_object_placement(image.id,image.anchor,size);
                }
            });
            const auto edited=document.checkpoint();document.undo();
            if(document.snapshot()->paragraphs!=original->paragraphs || document.snapshot()->objects.size()!=original->objects.size()) throw std::runtime_error("Complete document Undo changed source");
            document.redo();imported.checkpoint=document.checkpoint();
            if(imported.checkpoint.state->paragraphs!=edited.state->paragraphs) throw std::runtime_error("Complete document Redo changed edited content");
        }
        // Recovery is part of the interchange contract, including new semantics.
        std::cout<<"STAGE recovery\n"<<std::flush;
        const auto encoded=typelior::encode_checkpoint(imported.checkpoint);
        const auto checkpoint=typelior::decode_checkpoint(encoded);
        if(typelior::encode_checkpoint(checkpoint)!=encoded) throw std::runtime_error("Recovery changed the imported document");
        typelior::FontCatalog catalog(true); catalog.ensure_document(checkpoint.state);
        // Structural diagnostics contain sizes/identities only, never document text.
        for(const auto& table:checkpoint.state->tables) {
            std::cout<<"TABLE "<<table.id<<" ROWS "<<table.rows<<" WIDTHS";
            for(auto width:table.column_widths) std::cout<<' '<<width;
            std::cout<<'\n';
        }
        for(const auto& paragraph:checkpoint.state->paragraphs)
            std::cout<<"PARAGRAPH "<<paragraph->id<<" BYTES "<<paragraph->text.size()<<" SIZE "<<paragraph->style.character.size
                     <<" INDENTS "<<paragraph->style.layout.left_indent<<' '<<paragraph->style.layout.right_indent<<'\n';
        const auto layout=turjan::layout_document(checkpoint.state,catalog.bindings());
        std::filesystem::create_directories(output);
        turjan::PageRenderer renderer; renderer.write_pdf(layout,output/"native.pdf");
        const auto saved=turjan::export_docx(checkpoint.state);
        std::ofstream docx(output/"saved.docx",std::ios::binary);
        docx.write(reinterpret_cast<const char*>(saved.bytes.data()),static_cast<std::streamsize>(saved.bytes.size()));
        std::ofstream recovery(output/"checkpoint.bin",std::ios::binary);
        recovery.write(reinterpret_cast<const char*>(encoded.data()),static_cast<std::streamsize>(encoded.size()));
        std::ofstream summary(output/"summary.json");
        summary<<"{\"pages\":"<<layout.pages.size()<<",\"paragraphs\":"<<checkpoint.state->paragraphs.size()
               <<",\"tables\":"<<checkpoint.state->tables.size()<<",\"layout_issues\":"<<layout.issues.size()
               <<",\"import_notices\":"<<imported.issues.size()<<"}\n";
        // IDs may be allocated differently after export. Compare retained line
        // geometry in page/source order; semantic formatting is checked by IO.
        std::ofstream geometry(output/"geometry.csv"); geometry<<std::setprecision(17);
        for(std::size_t page=0;page<layout.pages.size();++page) for(const auto& line:layout.pages[page].lines)
            geometry<<page<<','<<line.first<<','<<line.last<<','<<line.left<<','<<line.top<<','<<line.width<<','<<line.height<<','<<line.baseline
                    <<','<<static_cast<int>(line.rotation.direction)<<','<<line.rotation.x<<','<<line.rotation.y<<','<<line.rotation.width<<','<<line.rotation.height<<'\n';
        std::cout<<"PAGES "<<layout.pages.size()<<" PARAGRAPHS "<<checkpoint.state->paragraphs.size()<<" TABLES "<<checkpoint.state->tables.size()<<" LAYOUT_ISSUES "<<layout.issues.size()<<'\n';
        for(const auto& issue:layout.issues) {
            std::cout<<"ISSUE "<<static_cast<unsigned>(issue.kind)<<" PARAGRAPH "<<issue.at.paragraph<<" OFFSET "<<issue.at.byte_offset;
            const auto& story=turjan::find_story(*checkpoint.state,turjan::paragraph_story(*checkpoint.state,issue.at.paragraph));
            if(story.kind==turjan::StoryKind::table_cell) {const auto margins=turjan::cell_margins(turjan::find_table(*checkpoint.state,story.owner),story);std::cout<<" MARGINS "<<margins.left<<' '<<margins.right;}
            for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==issue.at.paragraph && line.first==issue.at.byte_offset) std::cout<<" WIDTH "<<line.width<<" IMAGES "<<line.images.size();
            std::cout<<'\n';
        }
        return layout.issues.empty() ? 0 : 4;
    } catch(const turjan::DocxUnsupported& error) {
        for(const auto& issue:error.issues()) std::cout<<"UNSUPPORTED "<<issue.code<<" | "<<issue.part<<'\n';
        return 3;
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
