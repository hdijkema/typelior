// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <turjan/render.h>
#include <turjan/notes.h>
#include <turjan/text_editor.h>
#include <turjan/docx.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<class F> void rejects(F action) {bool failed=false;try {action();}catch(const std::invalid_argument&) {failed=true;}require(failed,"Unsupported note layout was admitted");}
// Every retained source stop must belong to its own story and exact editing atom.
void geometry(const LayoutResult& layout) {
    for(std::size_t page=0;page<layout.pages.size();++page) for(const auto& line:layout.pages[page].lines) {
        require(line.story==paragraph_story(*layout.document,line.paragraph),"Line lost canonical story");
        const auto stops=editing_boundaries(*layout.document,line.paragraph);
        for(const auto& caret:line.carets) {
            require(std::binary_search(stops.begin(),stops.end(),caret.byte_offset),"Generated text created a source offset");
            const auto hit=hit_test(layout,page,caret.x,line.top+line.height/2);
            require(hit.at.paragraph==line.paragraph,"Note hit crossed story/paragraph");
        }
    }
}
// Retained source stays immutable while body/table references and long note
// stories share ordinary wrapping, pagination, glyph paint and font embedding.
void qualify(const std::vector<FontBinding>& fonts,const std::filesystem::path& output) {
    auto d=std::make_shared<Document>();ObjectId note=0,cell_note=0;ParagraphId text=0,cell=0;
    d->edit("Endnote document",[&](Edit& e) {
        auto page=e.state().page;page.width=6000;page.height=5200;page.margin_left=page.margin_right=500;page.margin_top=page.margin_bottom=500;e.set_page(page);
        e.insert({1,0},"Body begins. Body ends.");note=e.insert_note({1,12},AnchoredKind::endnote);
        text=find_story(e.state(),find_object(e.state(),note).content).blocks.front().id;
        std::string body="NOTE_ALPHA ";for(int i=0;i<180;++i) body+="retained endnote words ";e.insert({text,0},body);
        const auto table=e.insert_table(body_story,1,1,1);cell=find_story(e.state(),find_table(e.state(),table).cells.front()).blocks.front().id;
        e.insert({cell,0},"Table reference ");cell_note=e.insert_note({cell,16},AnchoredKind::endnote);
        const auto second=find_story(e.state(),find_object(e.state(),cell_note).content).blocks.front().id;e.insert({second,0},"NOTE_BETA");
        auto settings=e.state().notes;settings.endnotes.start=49;settings.endnotes.format=NoteNumberFormat::upper_roman;e.set_note_settings(settings);
    });
    const auto frozen=d->snapshot();const auto source=find_paragraph(*frozen,1).text;
    const auto layout=layout_document(frozen,fonts);require(layout.pages.size()>=3 && layout.issues.empty(),"Endnotes did not paginate cleanly");
    require(layout.document==frozen && d->snapshot()==frozen && find_paragraph(*frozen,1).text==source,"Layout mutated source text/revision");
    geometry(layout);
    std::size_t references=0,prefixes=0,note_pages=0;
    for(std::size_t n=0;n<layout.pages.size();++n) {
        bool notes=false;
        for(const auto& line:layout.pages[n].lines) {
            const auto kind=find_story(*frozen,line.story).kind;notes|=kind==StoryKind::endnote;
            for(const auto& run:line.runs) if(run.generated) {
                require(run.shaped.text.find('\xef')==std::string::npos,"Replacement character was painted as a note number");
                if(kind==StoryKind::endnote) ++prefixes;else ++references;
            }
        }
        if(notes) {++note_pages;require(!layout.pages[n].borders.empty(),"Note continuation lost its default separator");}
    }
    require(references==2 && prefixes==2 && note_pages>=2,"Reference/prefix count changed across pages");
    const auto boxes=selection_boxes(layout,{{{1,12}},{{1,15}}});require(boxes.size()==1 && boxes[0].width>0,"Atomic reference selection missing");
    const auto& lines=layout.pages[boxes[0].page].lines;
    bool atomic=false;for(const auto& line:lines) if(line.paragraph==1) for(const auto& cluster:line.clusters)
        if(cluster.first==12 && cluster.last==15) atomic=true;
    require(atomic,"Multi-glyph Roman label was not one source cluster");
    TextEditor editor(d);editor.select({{{text,0}},{{text,10}}});editor.insert("NOTE_EDIT");
    require(find_paragraph(*d->snapshot(),1).text==source,"Editing note body changed main text");
    require(d->undo() && d->snapshot()->paragraphs==frozen->paragraphs,"Undo lost independent note paragraph allocations");
    const auto repeated=layout_document(d->snapshot(),fonts);require(repeated.pages.size()==layout.pages.size(),"Undo changed note pagination");
    std::filesystem::create_directories(output);PageRenderer renderer;renderer.write_pdf(layout,output/"endnotes.pdf");
    for(std::size_t page=0;page<layout.pages.size();++page) {
        const auto image=renderer.rasterize(layout,page,0,0,400,347,1./15);
        std::ofstream file(output/("page-"+std::to_string(page)+".ppm"),std::ios::binary);
        file<<"P6\n"<<image.width<<' '<<image.height<<"\n255\n";file.write(reinterpret_cast<const char*>(image.rgb.data()),image.rgb.size());
    }
    Document reopened(import_docx(export_docx(frozen).bytes).checkpoint);
    const auto saved_layout=layout_document(reopened.snapshot(),fonts);
    require(saved_layout.pages.size()==layout.pages.size(),"Note DOCX roundtrip changed pagination");
    d->edit("Footnote with endnotes",[](Edit& e) {e.insert_note({1,0},AnchoredKind::footnote);});
    require(layout_document(d->snapshot(),fonts).profile.find("managed-footnotes-v1")!=std::string::npos,"Mixed footnote/endnote layout missing");
    d->undo();d->edit("Page-dependent endnotes",[](Edit& e) {auto s=e.state().notes;s.endnotes.restart=NoteRestart::each_page;e.set_note_settings(s);});rejects([&] {layout_document(d->snapshot(),fonts);});
}
// Empty note bodies still expose exactly one source caret after their generated
// prefix. The separator cannot survive on a page containing no note text.
void empty_and_keep(const std::vector<FontBinding>& fonts) {
    Document d;ParagraphId text=0;
    d.edit("Empty note",[&](Edit& e) {const auto id=e.insert_note({1,0},AnchoredKind::endnote);text=find_story(e.state(),find_object(e.state(),id).content).blocks.front().id;});
    auto layout=layout_document(d.snapshot(),fonts);geometry(layout);
    double natural=0;for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==text) natural=line.height;
    d.edit("Double note spacing",[&](Edit& e) {auto style=find_paragraph(e.state(),text).style;style.layout.line_spacing.value=480;e.set_style(text,style);});
    const auto doubled=layout_document(d.snapshot(),fonts);
    for(const auto& page:doubled.pages) for(const auto& line:page.lines) if(line.paragraph==text)
        require(std::abs(line.height-natural*2)<.001,"Generated prefix applied paragraph leading twice");
    d.undo();
    for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==text)
        require(line.carets.size()==1 && line.carets.front().byte_offset==0 && line.carets.front().x>line.left,"Empty note prefix invented source bytes");
    d.edit("Keep note",[&](Edit& e) {
        auto page=e.state().page;page.height=2200;page.margin_top=page.margin_bottom=300;e.set_page(page);
        std::string text_body;for(int n=0;n<32;++n) text_body+="line\n";e.insert({1,0},text_body);
        e.insert({text,0},"one\ntwo\nthree\nfour");auto style=find_paragraph(e.state(),text).style;style.layout.keep_lines=true;e.set_style(text,style);
    });
    layout=layout_document(d.snapshot(),fonts);geometry(layout);
    std::set<std::size_t> note_pages;
    for(std::size_t n=0;n<layout.pages.size();++n) {
        for(const auto& line:layout.pages[n].lines) if(line.paragraph==text) note_pages.insert(n);
        require(layout.pages[n].borders.empty()==!note_pages.contains(n),"Orphan/missing separator after keep-lines move");
    }
    require(note_pages.size()==1,"Feasible keep-lines note was split");
}
// Repeated visual table headers never clone note ownership. Nested/rotated cells
// and adjacent combining text use the same atomic marker shaping/measurement.
void source_contexts(const std::vector<FontBinding>& fonts) {
    Document d;ParagraphId cell=0;StoryId owner=0;ObjectId note=0,table=0;
    d.edit("Repeated reference",[&](Edit& e) {
        auto page=e.state().page;page.height=3600;page.margin_top=page.margin_bottom=300;e.set_page(page);
        table=e.insert_table(body_story,1,16,1);e.set_table_header_rows(table,1);
        owner=find_table(e.state(),table).cells.front();cell=find_story(e.state(),owner).blocks.front().id;
        note=e.insert_note({cell,0},AnchoredKind::endnote);
        for(std::size_t row=0;row<16;++row) e.set_table_row_height(table,row,{RowHeightRule::exact,400});
    });
    auto layout=layout_document(d.snapshot(),fonts);std::size_t copies=0,prefixes=0;
    for(const auto& page:layout.pages) for(const auto& line:page.lines) for(const auto& run:line.runs) if(run.generated) {
        if(line.paragraph==cell) ++copies;else ++prefixes;
    }
    require(copies>=3 && prefixes==1 && note_labels(*d.snapshot()).size()==1,"Repeated header cloned/renumbered an endnote");
    require(!table_content_widths(*d.snapshot(),table,8000,fonts).empty(),"Intrinsic note reference measurement failed");
    d.edit("Rotate reference",[&](Edit& e) {e.set_cell_text_direction(owner,CellTextDirection::clockwise);});
    layout=layout_document(d.snapshot(),fonts);require(layout.pages.size()>=3,"Rotated reference geometry failed");
    Document nested;nested.edit("Nested reference",[](Edit& e) {
        const auto outer=e.insert_table(body_story,1,1,1);const auto cell=find_table(e.state(),outer).cells.front();
        const auto inner=e.insert_table(cell,1,1,1);e.insert_note({find_story(e.state(),find_table(e.state(),inner).cells.front()).blocks.front().id,0},AnchoredKind::endnote);
    });
    layout=layout_document(nested.snapshot(),fonts);require(layout.pages.front().cells.size()==2,"Nested note reference lost cell ownership");geometry(layout);
    Document combining;combining.edit("Adjacent mark",[](Edit& e) {e.insert({1,0},"A\xcc\x81");e.insert_note({1,1},AnchoredKind::endnote);});
    layout=layout_document(combining.snapshot(),fonts);geometry(layout);
    require(!selection_boxes(layout,{{{1,1}},{{1,4}}}).empty(),"Note next to combining text lost editing sides");
    Document wrapped;wrapped.edit("Attached marker",[](Edit& e) {e.insert({1,0},"lead word");e.insert_note({1,9},AnchoredKind::endnote);});
    const auto full=layout_document(wrapped.snapshot(),fonts).pages.front().lines.front().width;
    wrapped.edit("Narrow body",[&](Edit& e) {auto page=e.state().page;page.margin_left=page.margin_right=100;page.width=200+static_cast<Twips>(std::floor(full-1));e.set_page(page);});
    layout=layout_document(wrapped.snapshot(),fonts);bool attached=false;
    for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==1) {
        require(line.first!=9,"Reference was orphaned from its preceding word");
        attached|=line.first==5 && line.last==12;
    }
    require(attached,"Attached reference did not wrap with its word");
    d.edit("Hidden reference",[&](Edit& e) {CharacterFormatPatch p;p.hidden=true;e.format_characters(cell,0,3,p);});rejects([&] {layout_document(d.snapshot(),fonts);});
    d.undo();d.edit("Note table",[&](Edit& e) {e.insert_table(find_object(e.state(),note).content,1,1,1);});rejects([&] {layout_document(d.snapshot(),fonts);});
}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Supply pinned font and isolated output");std::ifstream input(argv[1],std::ios::binary);FontFace face(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(input),{}});
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{face}}};qualify(fonts,argv[2]);empty_and_keep(fonts);source_contexts(fonts);
        std::cout<<"PASS endnote source glyphs, story flow, page continuations, source editing/history and conservative admission\n";
    }catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
