// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/layout.h>
#include <turjan/render.h>
#include <turjan/docx.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace turjan;
namespace {
void require(bool v,const char* message) { if(!v) throw std::runtime_error(message); }
const LineBox& line(const LayoutResult& result,ParagraphId id) {
    for(const auto& page:result.pages) for(const auto& l:page.lines) if(l.paragraph==id) return l;
    throw std::runtime_error("Missing contextual paragraph line");
}
void close(double a,double b,const char* message) { require(std::abs(a-b)<.001,message); }
// Compare actual line gaps, not the private spacing helper, including direct
// formatting on equal style IDs and unequal IDs with a shared base definition.
void body(const std::vector<FontBinding>& fonts,const std::filesystem::path& output) {
    for(int mode=0;mode<6;++mode) {
        Document d; ParagraphId second=0;
        d.edit("Contextual pair",[&](Edit& edit) {
            NamedStyle a; a.name="Spacing"; a.layout.line_spacing=LineSpacing{LineSpacingRule::exact,240};
            a.layout.space_after=mode==5 ? 320 : 200; a.layout.space_before=240; a.layout.contextual_spacing=mode==0 || mode==1 || mode==4;
            const auto first=edit.add_named_style(a); edit.apply_named_style(1,first); edit.insert({1,0},"First");
            second=edit.append_paragraph("Second"); edit.apply_named_style(second,first);
            auto s=find_paragraph(edit.state(),second).style; s.character.tracking=10; s.character_origin=StyleOrigin::direct;
            s.layout.contextual_spacing=mode==1 || mode==3 || mode==5; s.layout_origin=StyleOrigin::direct; edit.set_style(second,s);
            if(mode==4) { NamedStyle b; b.name="Different"; b.based_on=first; const auto other=edit.add_named_style(b); edit.apply_named_style(second,other); }
        });
        const auto snapshot=d.snapshot(); const auto result=layout_document(snapshot,fonts);
        require(result.issues.empty(),"Contextual body layout has issues");
        const auto& a=line(result,1);const auto& b=line(result,second);
        const double expected=mode==0 ? 40 : mode==5 ? 80 : mode==1 || mode==3 ? 0 : 240;
        close(b.top-a.top-a.height,expected,"Same-style contextual gap differs from the declared one-sided/both-sided rule");
        require(d.snapshot()==snapshot && find_paragraph(*snapshot,second).style.layout.space_before==240,"Layout rewrote authored spacing");
        const auto imported=import_docx(export_docx(snapshot).bytes);
        require(imported.issues.empty(),"Contextual DOCX unexpectedly lost features");
        const auto reopened=layout_document(imported.checkpoint.state,fonts);
        const auto& ra=reopened.pages[0].lines[0]; const auto& rb=reopened.pages[0].lines[1];
        close(rb.top-ra.top-ra.height,expected,"Reopened contextual DOCX changed geometry");
        if(mode==0) { PageRenderer renderer; renderer.write_pdf(result,output/"one-sided.pdf"); }
    }
}
// Cells use the same gap before measuring row heights, splitting units or rotating
// columns. Table boundaries and story ownership must never create adjacency.
void cells(const std::vector<FontBinding>& fonts) {
    for(int direction=0;direction<2;++direction) {
        std::vector<double> heights;
        for(bool enabled:{false,true}) {
            Document d; ObjectId table=0; ParagraphId first=0,second=0;
            d.edit("Cell context",[&](Edit& edit) {
                edit.set_page({6000,3600,120,120,120,120});
                table=edit.insert_table(body_story,1,1,1); const auto story=find_table(edit.state(),table).cells[0];
                first=find_story(edit.state(),story).blocks[0].id;edit.insert({first,0},"First");
                second=edit.append_paragraph(story,"Second"); const auto third=edit.append_paragraph(story,"Third");
                for(auto id:{first,second,third}) { auto s=find_paragraph(edit.state(),id).style;
                    s.layout.space_before=240; s.layout.space_after=200; s.layout.contextual_spacing=enabled;
                    s.layout.line_spacing={LineSpacingRule::exact,240};edit.set_style(id,s); }
                if(direction) edit.set_cell_text_direction(story,CellTextDirection::clockwise);
            });
            const auto result=layout_document(d.snapshot(),fonts); require(result.issues.empty(),"Contextual cell flow has issues");
            const auto& b=line(result,second);const LineBox* last=&line(result,first);
            for(const auto& page:result.pages) for(const auto& l:page.lines) if(l.paragraph==first) last=&l;
            close(b.top-last->top-last->height,enabled ? 0 : 240,"Cell contextual gap differs from body rule");
            heights.push_back(result.pages.back().cells.back().height);
            if(direction) { const auto widths=table_content_widths(*d.snapshot(),table,5760,fonts);require(!widths.empty(),"Rotated AutoFit lost contextual cell"); }
        }
        if(!direction) close(heights[0]-heights[1],480,"Auto row measurement used authored instead of effective spacing");
    }
    Document d;
    d.edit("Keep contextual chain",[](Edit& edit) {
        edit.set_page({6000,1260,120,120,120,120}); edit.insert({1,0},"First");
        const auto second=edit.append_paragraph("Second"); const auto third=edit.append_paragraph("Third");
        for(auto id:{ParagraphId(1),second,third}) { auto s=find_paragraph(edit.state(),id).style;
            s.layout.space_before=120; s.layout.space_after=200; s.layout.contextual_spacing=true;
            s.layout.keep_with_next=id!=third; s.layout.line_spacing={LineSpacingRule::exact,240};edit.set_style(id,s); }
    });
    const auto result=layout_document(d.snapshot(),fonts);
    require(result.pages.size()==1 && result.issues.empty(),"Keep lookahead reserved suppressed paragraph spacing");
}
// Compare split-row placement and ensure nested table/cell/story boundaries do
// not accidentally become same-style paragraph boundaries.
void fragments_and_boundaries(const std::vector<FontBinding>& fonts) {
    std::vector<std::size_t> counts;
    for(bool enabled:{false,true}) {
        Document d; StoryId cell=0; std::vector<ParagraphId> ids;
        d.edit("Contextual split row",[&](Edit& edit) {
            edit.set_page({6000,1600,120,120,120,120});
            const auto table=edit.insert_table(body_story,1,1,1);cell=find_table(edit.state(),table).cells[0];
            edit.set_table_row_height(table,0,{RowHeightRule::automatic,0,true});
            const auto first=find_story(edit.state(),cell).blocks[0].id;edit.insert({first,0},"First");ids.push_back(first);
            for(int i=1;i<8;++i) ids.push_back(edit.append_paragraph(cell,"Following"));
            for(auto id:ids) { auto s=find_paragraph(edit.state(),id).style;s.layout.contextual_spacing=enabled;
                s.layout.space_before=120;s.layout.space_after=200;s.layout.line_spacing={LineSpacingRule::exact,240};edit.set_style(id,s); }
        });
        const auto snapshot=d.snapshot();const auto result=layout_document(snapshot,fonts);
        require(result.issues.empty(),"Contextual split row has layout issues");counts.push_back(result.pages.size());
        std::size_t consumed=0;
        for(const auto& page:result.pages) {
            const LineBox* previous=nullptr;
            for(const auto& l:page.lines) if(l.story==cell) {
                require(consumed<ids.size() && l.paragraph==ids[consumed++],"Split row lost/duplicated paragraph order");
                if(previous) close(l.top-previous->top-previous->height,enabled ? 0 : 200,"Fragment restored suppressed spacing");
                previous=&l;
            }
        }
        require(consumed==ids.size() && d.snapshot()==snapshot,"Split row changed contextual source");
    }
    require(counts[1]<counts[0],"Suppressed spacing did not reduce split-row pagination");
    std::vector<double> geometry;
    for(bool enabled:{false,true}) {
        Document d;
        d.edit("Nested boundaries",[&](Edit& edit) {
            const auto table=edit.insert_table(body_story,1,1,2);const auto cells=find_table(edit.state(),table).cells;
            const auto child=edit.insert_table(cells[0],1,1,1);edit.append_paragraph(cells[0],"After child");
            for(const auto& p:edit.state().paragraphs) { auto s=p->style;s.layout.contextual_spacing=enabled;
                s.layout.space_before=120;s.layout.space_after=200;s.layout.line_spacing={LineSpacingRule::exact,240};edit.set_style(p->id,s); }
            (void)child;
        });
        const auto result=layout_document(d.snapshot(),fonts);require(result.issues.empty(),"Nested boundary fixture has issues");
        std::vector<double> current;for(const auto& page:result.pages) {for(const auto& l:page.lines)current.push_back(l.top);for(const auto& c:page.cells)current.push_back(c.height);}
        if(enabled) require(current==geometry,"Contextual spacing crossed a table or cell/story boundary");else geometry=std::move(current);
    }
}
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and output directory");
        std::ifstream input(argv[1],std::ios::binary); const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
        const std::filesystem::path output(argv[2]);std::filesystem::create_directories(output);
        body(fonts,output);cells(fonts);fragments_and_boundaries(fonts);
        std::cout<<"PASS contextual spacing: one/both sides, identity, direct formatting, cells/rotation, row height, keep lookahead, DOCX and PDF\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
