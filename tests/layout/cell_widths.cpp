// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/table_cell_widths.h"
#include <turjan/document.h>
#include <iostream>
#include <numeric>
#include <stdexcept>
using namespace turjan;
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
// Shared-grid width edits conserve exact totals and reject ambiguous overlapping
// spans without mutating source. Model-only: no FLTK or display is required.
int main() {
 try {
    Document d; ObjectId id=0; StoryId merged=0;
    d.edit("Width fixture",[&](Edit& e) { id=e.insert_table(body_story,0,3,3); merged=e.merge_table_cells(id,{0,0,1,2}); });
    const auto state=d.snapshot(); const auto& t=find_table(*state,id);
    const std::vector<Twips> widths{1200,2400,1800};
    auto resized=typelior::cell_column_widths(t,widths,{merged},3000,false);
    require(resized==std::vector<Twips>{1000,2000,1800},"Merged physical width lost ratio or unselected column");
    resized=typelior::cell_column_widths(t,widths,{merged},2700,true);
    require(resized==std::vector<Twips>{900,1800,2700},"Percent span did not retain table total");
    const auto a=table_cell_at(t,1,0),b=table_cell_at(t,2,0),c=table_cell_at(t,1,2);
    resized=typelior::cell_column_widths(t,widths,{a,b,c},1500,false);
    require(resized==std::vector<Twips>{1500,2400,1500},"Duplicate same-column owners applied width twice");
    resized=typelior::cell_column_widths(t,widths,{a,table_cell_at(t,1,1),c},1800,true);
    require(resized==std::vector<Twips>{1800,1800,1800},"Equal percent full selection failed");
    for(int mode=0;mode<4;++mode) {
        bool rejected=false;
        try {
            if(mode==0) (void)typelior::cell_column_widths(t,widths,{merged,a},1800,false);
            if(mode==1) (void)typelior::cell_column_widths(t,widths,{merged},5400,true);
            if(mode==2) (void)typelior::cell_column_widths(t,widths,{a},0,false);
            if(mode==3) (void)typelior::cell_column_widths(t,widths,{a,table_cell_at(t,1,1),c},1500,true);
        } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && d.snapshot()==state,"Invalid cell width mutated source or was accepted");
    }
    std::cout<<"PASS shared-grid cell widths: physical/percent, merged spans, deduplication, conservation and rejected ambiguity\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
