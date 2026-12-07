// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <cmath>
using namespace turjan;
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
// Owned model/font/PDF proof: live table defaults, independent nested cells,
// unbroken LF lines, exact inline fit, stable source/history and caret geometry.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply font and artifacts"); std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    Document d; ObjectId id=0,child=0; StoryId wrapped=0,unwrapped=0,fitted=0; ParagraphId fit_paragraph=0;
    const std::string source="Cell source caf\xc3\xa9 with several words that need more width";
    d.edit("Cell options fixture",[&](Edit& edit) {
        edit.set_page({7200,10000,300,300,300,300}); id=edit.insert_table(body_story,1,3,2); edit.set_table_column_widths(id,{1800,4200});
        auto props=find_table(edit.state(),id).properties; props.cell_margins={200,260,300,180}; edit.set_table_properties(id,props);
        for(std::size_t row=0;row<3;++row) {
            const auto cell=table_cell_at(find_table(edit.state(),id),row,0); const auto p=find_story(edit.state(),cell).blocks.front().id;
            edit.insert({p,0},source+(row==2 ? "\nShort" : ""));
            if(row==0) wrapped=cell;
            if(row==1) { unwrapped=cell; edit.set_cell_options(cell,{false,false,true}); }
            if(row==2) { fitted=cell; fit_paragraph=p; edit.set_cell_options(cell,{true,true,true}); }
        }
        child=edit.insert_table(table_cell_at(find_table(edit.state(),id),0,1),1,1,1);
    });
    const auto original=d.snapshot(); const auto out=layout_document(original,fonts);
    std::size_t counts[3]{}; const StoryId owners[]{wrapped,unwrapped,fitted};
    for(const auto& page:out.pages) for(const auto& line:page.lines) {
        for(int n=0;n<3;++n) if(line.story==owners[n]) ++counts[n];
        if(line.story==fitted && !line.runs.empty()) {
            require(std::abs(line.width-1360)<.001,"Cell fit did not use resolved inner width");
            require(line.carets.back().x<=line.left+line.width+.001,"Fit caret escaped inline geometry");
            if(line.first>0) require(line.runs.front().inline_scale==1,"Short fitted text stretched glyphs instead of spacing clusters");
            require(line.runs.front().inline_scale>0 && line.runs.front().shaped.size==220,"Fit changed font height or lost derived outline scale");
            const auto point=line_point(line,line.carets[1].x,line.top+line.height/2);
            require(hit_test(out,0,point.x,point.y).at.paragraph==fit_paragraph,"Fitted source hit another owner");
        }
    }
    require(counts[0]>1 && counts[1]==1 && counts[2]==2,"Wrap/no-wrap/explicit-LF fit line counts differ");
    require(cell_margins(find_table(*original,id),find_story(*original,fitted))==CellMargins{200,260,300,180},"Table defaults did not resolve");
    const auto child_cell=find_table(*original,child).cells.front(); require(cell_margins(find_table(*original,child),find_story(*original,child_cell))==CellMargins{},"Parent defaults leaked into nested table");
    d.edit("Opt out",[&](Edit& edit) { edit.set_cell_options(fitted,{true,true,false}); });
    require(find_story(*d.snapshot(),fitted).margins==CellMargins{200,260,300,180},"Opt out did not materialize visible margins");
    d.edit("Change defaults",[&](Edit& edit) { auto p=find_table(edit.state(),id).properties; p.cell_margins={100,100,100,100}; edit.set_table_properties(id,p); });
    require(cell_margins(find_table(*d.snapshot(),id),find_story(*d.snapshot(),fitted)).top==200 && cell_margins(find_table(*d.snapshot(),id),find_story(*d.snapshot(),wrapped)).top==100,"Explicit/inherited cell margins did not stay distinct");
    d.undo(); d.undo(); require(find_story(*d.snapshot(),fitted).cell_options.inherit_margins && find_paragraph(*d.snapshot(),fit_paragraph).text==source+"\nShort","Options Undo changed source/policy");
    const auto restored=layout_document(d.snapshot(),fonts); require(restored.pages[0].cells==out.pages[0].cells,"Options Undo lost physical frames");
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer; renderer.write_pdf(restored,directory/"cell-options.pdf");
    std::cout<<"PASS cell wrap/fit, source/hit/Undo, inherited/explicit and nested margins\n"; return 0;
 } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
