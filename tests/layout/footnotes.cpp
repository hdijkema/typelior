// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <turjan/notes.h>
#include <turjan/render.h>
#include <turjan/text_editor.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<class F> void rejects(F action) {bool failed=false;try {action();}catch(const std::invalid_argument&) {failed=true;}require(failed,"Unsupported footnote flow silently admitted");}
ParagraphId content(Edit& e,ObjectId note) {return find_story(e.state(),find_object(e.state(),note).content).blocks.front().id;}
// Every primary reference precedes its note start; note lines remain unique,
// source-addressable and physically below the main text/cell geometry.
void validate(const LayoutResult& layout) {
    std::map<ObjectId,std::size_t> references,starts;
    std::set<std::tuple<ParagraphId,std::size_t,std::size_t>> source;
    const auto labels=note_labels(*layout.document);
    for(std::size_t n=0;n<layout.pages.size();++n) {
        double body=layout.document->page.margin_top,foot=1e20;
        for(const auto& row:layout.pages[n].rows) body=std::max(body,row.top+row.height);
        for(const auto& line:layout.pages[n].lines) {
            const auto& story=find_story(*layout.document,line.story);
            require(paragraph_story(*layout.document,line.paragraph)==line.story,"Footnote lost source story");
            if(story.kind==StoryKind::footnote) {
                starts.try_emplace(story.owner,n);foot=std::min(foot,line.top);
                require(source.emplace(line.paragraph,line.first,line.last).second,"Footnote source line painted twice");
                require(line.top+line.height<=layout.document->page.height-layout.document->page.margin_bottom+.001,"Footnote escaped page bottom");
            } else body=std::max(body,line.top+line.height);
            for(const auto& label:labels) if(label.kind==AnchoredKind::footnote && line.paragraph==label.at.paragraph && label.at.byte_offset>=line.first && label.at.byte_offset<line.last)
                references.try_emplace(label.note,n);
            const auto boundaries=editing_boundaries(*layout.document,line.paragraph);
            for(const auto& stop:line.carets) require(std::binary_search(boundaries.begin(),boundaries.end(),stop.byte_offset),"Footnote invented an editable numeral offset");
        }
        require(foot==1e20 || foot>=body+119,"Main text/table overlaps footer or separator");
    }
    require(references.size()==starts.size(),"Footnote reference/body count differs");
    for(const auto& [id,page]:references) require(starts.contains(id) && starts.at(id)>=page,"Footnote starts before its reference or disappeared");
}
// A long note and later references exercise carried paragraphs, live source edits,
// exact Undo, immutable readers and both supported physical placement policies.
void flow(const std::vector<FontBinding>& fonts,const std::filesystem::path& output) {
    auto d=std::make_shared<Document>();ObjectId alpha=0,beta=0;ParagraphId text=0;
    d->edit("Footnote document",[&](Edit& e) {
        auto page=e.state().page;page.width=6000;page.height=5200;page.margin_left=page.margin_right=500;page.margin_top=page.margin_bottom=500;e.set_page(page);
        e.insert({1,0},"BODY_START Alpha");alpha=e.insert_note({1,16},AnchoredKind::footnote);text=content(e,alpha);
        std::string note="FOOT_ALPHA ";for(int n=0;n<180;++n) note+="retained footnote words ";e.insert({text,0},note);
        std::string body;for(int n=0;n<45;++n) body+="\nBody following text.";body+="\nSecond reference ";
        e.insert({1,find_paragraph(e.state(),1).text.size()},body);
        beta=e.insert_note({1,find_paragraph(e.state(),1).text.size()},AnchoredKind::footnote);e.insert({content(e,beta),0},"FOOT_BETA");
        e.insert({1,find_paragraph(e.state(),1).text.size()},"\nBODY_END");
    });
    const auto frozen=d->snapshot();const auto layout=layout_document(frozen,fonts);validate(layout);
    require(layout.pages.size()>=3 && layout.issues.empty(),"Long footnote did not paginate cleanly");
    require(d->snapshot()==frozen && layout.document==frozen,"Footnote layout changed canonical state");
    TextEditor editor(d);editor.select({{{text,0}},{{text,10}}});editor.insert("EDITED");
    validate(layout_document(d->snapshot(),fonts));d->undo();
    require(d->snapshot()->paragraphs==frozen->paragraphs,"Footnote Undo lost exact source allocations");
    d->edit("Move references",[](Edit& e) {e.insert({1,0},"Extra leading paragraph\nExtra line\nExtra line\n");});
    validate(layout_document(d->snapshot(),fonts));d->undo();
    require(layout_document(d->snapshot(),fonts).pages.size()==layout.pages.size(),"Footnote Undo changed page count");
    std::filesystem::create_directories(output);PageRenderer renderer;renderer.write_pdf(layout,output/"footnotes.pdf");
    for(std::size_t n=0;n<layout.pages.size();++n) {
        const auto image=renderer.rasterize(layout,n,0,0,400,347,1./15);
        std::ofstream file(output/("page-"+std::to_string(n)+".ppm"),std::ios::binary);file<<"P6\n400 347\n255\n";file.write(reinterpret_cast<const char*>(image.rgb.data()),image.rgb.size());
    }
    d->edit("Page numbering remains gated",[](Edit& e) {auto policy=e.state().notes;policy.footnotes.restart=NoteRestart::each_page;e.set_note_settings(policy);});
    rejects([&] {layout_document(d->snapshot(),fonts);});
}
// Short footnotes reserve their complete height, remain on the reference page and
// can be placed immediately beneath text instead of at the physical page bottom.
void placement(const std::vector<FontBinding>& fonts) {
    Document d;ParagraphId foot=0;
    d.edit("Short note",[&](Edit& e) {e.insert({1,0},"Body");const auto note=e.insert_note({1,4},AnchoredKind::footnote);foot=content(e,note);e.insert({foot,0},"A short note.");});
    auto a=layout_document(d.snapshot(),fonts);validate(a);double bottom=0;
    for(const auto& line:a.pages[0].lines) if(line.paragraph==foot) bottom=line.top+line.height;
    require(std::abs(bottom-(d.snapshot()->page.height-d.snapshot()->page.margin_bottom))<.001,"Default footnote is not at page bottom");
    d.edit("Beneath text",[](Edit& e) {auto p=e.state().notes;p.footnote_placement=FootnotePlacement::beneath_text;e.set_note_settings(p);});
    auto b=layout_document(d.snapshot(),fonts);validate(b);double below=0;
    for(const auto& line:b.pages[0].lines) if(line.paragraph==foot) below=line.top+line.height;
    require(below<bottom-1000,"Beneath-text setting had no physical effect");
    d.edit("Mixed notes",[](Edit& e) {const auto note=e.insert_note({1,0},AnchoredKind::endnote);e.insert({content(e,note),0},"END_MARK");});
    validate(layout_document(d.snapshot(),fonts));
}
// Repeated/nested table geometry shares the allocator. A reference-bearing row
// stays intact and cannot silently lose its note when the row would need splitting.
void tables(const std::vector<FontBinding>& fonts) {
    Document d;ObjectId table=0,note=0;
    d.edit("Header note",[&](Edit& e) {
        auto page=e.state().page;page.height=4000;page.margin_top=page.margin_bottom=400;e.set_page(page);
        table=e.insert_table(body_story,1,16,1);e.set_table_header_rows(table,1);
        const auto owner=find_table(e.state(),table).cells.front();const auto p=find_story(e.state(),owner).blocks.front().id;
        note=e.insert_note({p,0},AnchoredKind::footnote);e.insert({content(e,note),0},"Header footnote");
        for(std::size_t n=0;n<16;++n) e.set_table_row_height(table,n,{RowHeightRule::exact,400});
    });
    auto layout=layout_document(d.snapshot(),fonts);validate(layout);
    std::size_t prefixes=0;for(const auto& page:layout.pages) for(const auto& line:page.lines)
        if(line.story==find_object(*d.snapshot(),note).content) for(const auto& run:line.runs) prefixes+=run.generated;
    require(prefixes==1 && layout.pages.size()>=3,"Repeated header cloned its footnote");
    d.edit("Oversized referenced row",[&](Edit& e) {e.set_table_row_height(table,0,{RowHeightRule::exact,10000});});rejects([&] {layout_document(d.snapshot(),fonts);});
}
// Feasible main-text keeps include the successor's footnote allocation; a heading
// must not be stranded when its successor gains a footer on the following page.
void keeps(const std::vector<FontBinding>& fonts) {
    Document d;ParagraphId heading=0,reference=0;
    d.edit("Kept heading",[&](Edit& e) {
        e.set_page({9000,1600,100,100,100,100});ParagraphStyle style;style.layout.line_spacing={LineSpacingRule::exact,200};
        e.insert({1,0},"fill\nfill\nfill\nfill");e.set_style(1,style);
        heading=e.append_paragraph("Heading");style.layout.keep_with_next=true;e.set_style(heading,style);
        reference=e.append_paragraph("Reference");style.layout.keep_with_next=false;e.set_style(reference,style);
        const auto note=e.insert_note({reference,9},AnchoredKind::footnote);const auto p=content(e,note);e.insert({p,0},"one\ntwo\nthree");e.set_style(p,style);
    });
    const auto layout=layout_document(d.snapshot(),fonts);validate(layout);std::size_t a=999,b=998;
    for(std::size_t n=0;n<layout.pages.size();++n) for(const auto& line:layout.pages[n].lines) {if(line.paragraph==heading) a=n;if(line.paragraph==reference) b=n;}
    require(a==b,"Footer stranded a feasible keep-with-next heading");
}
// Two references on one line cannot split across pages. A long first note may
// delay the second note's start, but must never reject or reorder its content.
void adjacent(const std::vector<FontBinding>& fonts) {
    Document d;ParagraphId first=0,second=0;
    d.edit("Adjacent long footnotes",[&](Edit& e) {
        e.set_page({6000,2200,500,500,200,200});e.insert({1,0},"Two references");
        const auto a=e.insert_note({1,14},AnchoredKind::footnote);first=content(e,a);
        const auto b=e.insert_note({1,17},AnchoredKind::footnote);second=content(e,b);
        std::string text="FIRST";for(int n=0;n<60;++n) text+="\ncontinued";
        e.insert({first,0},text);e.insert({second,0},"SECOND");
    });
    const auto layout=layout_document(d.snapshot(),fonts);validate(layout);
    std::size_t first_page=999,last_page=0,second_page=999;
    for(std::size_t n=0;n<layout.pages.size();++n) for(const auto& line:layout.pages[n].lines) {
        if(line.paragraph==first) {first_page=std::min(first_page,n);last_page=n;}
        if(line.paragraph==second) second_page=n;
    }
    require(first_page==0 && second_page>=last_page && second_page>0,"Adjacent note order/start policy is inconsistent");
    require(second_page<layout.pages.size(),"Second adjacent footnote disappeared");
}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Supply pinned font and isolated output");std::ifstream input(argv[1],std::ios::binary);FontFace face(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(input),{}});
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{face}}};flow(fonts,argv[2]);placement(fonts);tables(fonts);keeps(fonts);adjacent(fonts);
        std::cout<<"PASS footnote reservation, continuation, source/history, placement and table references\n";
    }catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
