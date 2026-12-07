// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <algorithm>
using namespace turjan;
// Native counterparts of the eight owned Word option probes. This creates model
// inputs directly, not by reading DOCX, so it only qualifies declared semantics.
int main(int argc,char** argv) {
 try {
    if(argc!=3) throw std::invalid_argument("Supply font and artifacts");
    std::ifstream input(argv[1],std::ios::binary); const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    const std::vector<FontBinding> fonts{{"Liberation Serif",false,false,{FontFace(bytes)}}};
    const auto directory=std::filesystem::path(argv[2]); std::filesystem::create_directories(directory); PageRenderer renderer;
    const std::string source="Cell source caf\xc3\xa9 with several words that need more width";
    std::ofstream report(directory/"native.csv"); report<<"case,lines,pages,first_width,last_width\n";
    for(const std::string name:{"wrap-long","nowrap-long","fit-long","plain-short","fit-short","fit-break","margin-inherited","margin-explicit"}) {
        Document d; StoryId cell=0; ParagraphId paragraph=0;
        d.edit("Word option counterpart",[&](Edit& edit) {
            edit.set_page({7200,10000,300,300,300,300}); const auto id=edit.insert_table(body_story,0,1,1); edit.set_table_column_widths(id,{1800});
            auto props=find_table(edit.state(),id).properties; props.cell_margins={200,260,300,180}; edit.set_table_properties(id,props);
            cell=find_table(edit.state(),id).cells.front(); paragraph=find_story(edit.state(),cell).blocks.front().id;
            const bool fit=name.starts_with("fit-"); edit.set_cell_options(cell,{name!="nowrap-long",fit,true});
            if(name=="margin-explicit") edit.set_cell_margins(cell,{400,400,400,400});
            const auto text=name.find("short")!=std::string::npos ? std::string("Short") : name.starts_with("margin-") ? std::string("Margin") : source+(name=="fit-break" ? "\nShort" : "");
            edit.insert({paragraph,0},text); auto style=find_paragraph(edit.state(),paragraph).style;
            style.layout.space_before=0; style.layout.space_after=0; style.layout.line_spacing={LineSpacingRule::exact,264}; style.layout.widow_control=false; edit.set_style(paragraph,style);
        });
        const auto out=layout_document(d.snapshot(),fonts); std::vector<const LineBox*> lines;
        for(const auto& page:out.pages) for(const auto& line:page.lines) if(line.story==cell && !line.runs.empty()) lines.push_back(&line);
        if(lines.empty()) throw std::runtime_error("Option counterpart lost cell text");
        report<<name<<','<<lines.size()<<','<<out.pages.size()<<','<<lines.front()->width<<','<<lines.back()->width<<'\n';
        renderer.write_pdf(out,directory/(name+".pdf"));
    }
    std::cout<<"PASS eight native cell-option counterparts\n"; return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
