// SPDX-License-Identifier: LGPL-3.0-or-later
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
        if(argc!=3) throw std::invalid_argument("Usage: typelior-docx-render INPUT.docx NEW_OUTPUT_DIRECTORY");
        const auto output=std::filesystem::path(argv[2]);
        if(std::filesystem::exists(output)) throw std::invalid_argument("Choose a fresh output directory");
        const auto imported=turjan::import_docx(typelior::read_docx_file(argv[1]));
        // Recovery is part of the interchange contract, including new semantics.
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
        return layout.issues.empty() ? 0 : 4;
    } catch(const turjan::DocxUnsupported& error) {
        for(const auto& issue:error.issues()) std::cout<<"UNSUPPORTED "<<issue.code<<" | "<<issue.part<<'\n';
        return 3;
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
