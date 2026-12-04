// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <turjan/fields.h>
#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
ParagraphId paragraph(const Snapshot& s,StoryId owner) {
    for(const auto& block:find_story(*s,owner).blocks) if(block.kind==BlockKind::paragraph) return block.id;
    throw std::runtime_error("Missing direct paragraph");
}
// A history comparison includes ownership, registry order, spans and text IDs;
// revisions/next-ID remain deliberately monotonic and are not content values.
std::string topology(const Snapshot& s) {
    std::ostringstream out;
    for(const auto& story:s->stories) { out<<"S"<<story.id<<":"<<story.owner; for(const auto& b:story.blocks) out<<"/"<<int(b.kind)<<":"<<b.id; }
    for(const auto& t:s->tables) {
        out<<"T"<<t.id<<":"<<t.rows<<":"<<t.columns<<":"<<int(t.properties.alignment)<<":"<<t.properties.left_indent<<t.properties.title<<t.properties.description;
        for(auto c:t.cells) out<<"C"<<c;
        for(auto w:t.column_widths) out<<"W"<<w;
        for(auto a:t.spans) out<<"A"<<a.row<<","<<a.column<<","<<a.rows<<","<<a.columns;
    }
    for(const auto& p:s->paragraphs) out<<"P"<<p->id<<":"<<p->text;
    return out.str();
}
template<class F> void reject(Document& document,F action,const char* message) {
    const auto before=document.snapshot(); bool failed=false;
    try { document.edit("Reject topology",action); } catch(const std::invalid_argument&) { failed=true; }
    require(failed && document.snapshot()==before,message);
}
}
// Split/join retain all authored owners/anchors, with a precise removable-gap
// policy and independent editor selections. Synthetic data only, no FLTK or IO.
int main() {
 try {
    auto doc=std::make_shared<Document>(); TextEditor editor(doc),other(doc);
    const auto id=editor.insert_table(4,3); const auto initial=find_table(*doc->snapshot(),id);
    doc->edit("Label and widths",[&](Edit& e) {
        e.set_table_column_widths(id,{900,1800,2700}); e.set_table_properties(id,{TableAlignment::right,0,"Table title","Description"});
        for(std::size_t n=0;n<initial.cells.size();++n) e.insert({paragraph(doc->snapshot(),initial.cells[n]),0},"Cell"+std::to_string(n));
        e.merge_table_cells(id,{0,0,1,2}); e.merge_table_cells(id,{2,0,2,1});
    });
    const auto lower_text=paragraph(doc->snapshot(),initial.cells[6]); BookmarkId mark=0; FieldId ref=0;
    doc->edit("Reference",[&](Edit& e) { mark=e.add_bookmark("retained",{{{lower_text,0}},{{lower_text,5}}}); ref=e.add_field(FieldKind::bookmark_text,{{1,0}},mark); });
    other.select_cells(id,initial.cells[6],initial.cells[6]);
    editor.select_cells(id,initial.cells[6],initial.cells[7]);
    TextEditor crossing(doc); crossing.select_cells(id,initial.cells[0],initial.cells.back());
    const auto before=doc->snapshot(); const auto before_shape=topology(before);
    const auto lower=editor.split_table(); const auto after=doc->snapshot();
    require(lower!=id && find_table(*after,id).rows==2 && find_table(*after,lower).rows==2,"Split row ownership failed");
    require(find_table(*after,lower).column_widths==std::vector<Twips>{900,1800,2700},"Split lost physical widths");
    require(find_table(*after,lower).properties==find_table(*after,id).properties,"Split lost table properties");
    require(find_story(*after,initial.cells[6]).owner==lower && table_cell_address(find_table(*after,lower),initial.cells[6])->rows==2,"Lower span did not rebase");
    require(other.table_selection() && other.table_selection()->table==lower && editor.table_selection()->table==lower,"Independent grid selections did not follow split ownership");
    require(!crossing.table_selection(),"Cross-table structural selection remained active after split");
    for(const auto& p:before->paragraphs) require(std::find(after->paragraphs.begin(),after->paragraphs.end(),p)!=after->paragraphs.end(),"Split cloned or modified paragraph text/style records");
    require(evaluate_field(*after,ref).text=="Cell6" && after->bookmarks.back().id==mark,"Split damaged reference identity/content");
    const auto& blocks=find_story(*after,body_story).blocks;
    const auto at=std::find(blocks.begin(),blocks.end(),Block{BlockKind::table,id});
    require(at!=blocks.end() && (at+1)->kind==BlockKind::paragraph && *(at+2)==Block{BlockKind::table,lower},"Split omitted explicit parent separator");
    const auto gap=(at+1)->id; require(find_paragraph(*after,gap).text.empty(),"Split separator has authored text");
    auto separator=doc->track({{{gap,0}},{{gap,0}}});
    require(table_join_candidate(*after,id)==lower && !table_join_candidate(*after,lower),"Join neighbor query ignored parent order");
    doc->undo(); require(topology(doc->snapshot())==before_shape && other.table_selection()->table==id && crossing.table_selection(),"Split Undo lost exact ownership/selection");
    require(separator.value().first.position.paragraph==lower_text,"Late separator caret Undo did not map to lower boundary");
    doc->redo(); require(topology(doc->snapshot())==topology(after) && separator.value().first.position.paragraph==gap,"Split Redo lost separator identity");
    // Both text/grid selections in the lower table follow join and its Undo.
    editor.select({{{paragraph(after,initial.cells[0]),0}},{{paragraph(after,initial.cells[0]),0}}});
    editor.join_table(); const auto joined=doc->snapshot();
    require(joined->tables.size()+1==after->tables.size() && find_table(*joined,id).rows==4,"Join retained duplicate table or lost rows");
    require(other.table_selection()->table==id && other.table_selection()->row==2 && separator.value().first.position.paragraph==lower_text,"Join did not map independent selections/gap caret");
    require(evaluate_field(*joined,ref).text=="Cell6","Join changed reference value");
    require(find_table(*joined,id).cells==find_table(*before,id).cells && find_table(*joined,id).spans==find_table(*before,id).spans,"Join did not restore original coverage");
    doc->undo(); require(topology(doc->snapshot())==topology(after) && separator.value().first.position.paragraph==gap && other.table_selection()->table==lower,"Join Undo lost separator or lower identity");
    doc->redo(); require(topology(doc->snapshot())==topology(joined),"Join Redo lost topology");
    reject(*doc,[&](Edit& e) { e.split_table(id,0); },"First-row split published state");
    reject(*doc,[&](Edit& e) { e.split_table(id,3); },"Crossing vertical span split published state");
    const auto lower_again=[&] { ObjectId result=0; doc->edit("Split again",[&](Edit& e) { result=e.split_table(id,2); }); return result; }();
    const auto current=doc->snapshot(); const auto& parent=find_story(*current,body_story).blocks;
    const auto top=std::find(parent.begin(),parent.end(),Block{BlockKind::table,id}); const auto separator_id=(top+1)->id;
    doc->edit("Keep separator text",[&](Edit& e) { e.insert({separator_id,0},"Keep me"); });
    require(!table_join_candidate(*doc->snapshot(),id),"Join would consume text");
    reject(*doc,[&](Edit& e) { e.join_tables(id); },"Join consumed authored separator text"); doc->undo();
    doc->edit("Keep separator reference",[&](Edit& e) { e.add_bookmark("gap",{{{separator_id,0}},{{separator_id,0}}}); });
    require(!table_join_candidate(*doc->snapshot(),id),"Join would consume referenced gap"); doc->undo();
    doc->edit("Keep separator field",[&](Edit& e) { e.add_field(FieldKind::page,{{separator_id,0}}); });
    require(!table_join_candidate(*doc->snapshot(),id),"Join would consume a field in the empty gap"); doc->undo();
    doc->edit("Different widths",[&](Edit& e) { e.set_table_column_widths(lower_again,{1000,1700,2700}); });
    reject(*doc,[&](Edit& e) { e.join_tables(id); },"Join changed incompatible widths"); doc->undo();
    doc->edit("Different metadata",[&](Edit& e) { e.set_table_properties(lower_again,{}); });
    require(!table_join_candidate(*doc->snapshot(),id),"Join discarded lower metadata"); doc->undo();
    // The identical contracts hold inside nested stories, including adjacent
    // table blocks without a gap and lower-table owned image resources.
    auto nested=std::make_shared<Document>(); TextEditor ne(nested);
    const auto outer=ne.insert_table(1,1); const auto parent_cell=find_table(*nested->snapshot(),outer).cells[0];
    const auto inner=ne.insert_table(2,2); const auto inner_table=find_table(*nested->snapshot(),inner);
    const auto image_at=paragraph(nested->snapshot(),inner_table.cells[2]);
    nested->edit("Image",[&](Edit& e) { const auto anchor=e.add_bookmark("image",{{{image_at,0}},{{image_at,0}}}); const std::uint8_t pixel[]{1,2,3,255}; e.add_image(anchor,{},1,1,pixel); });
    ObjectId bottom=0; nested->edit("Nested split",[&](Edit& e) { bottom=e.split_table(inner,1); });
    require(table_join_candidate(*nested->snapshot(),inner)==bottom && find_story(*nested->snapshot(),parent_cell).blocks.size()==5,"Nested split escaped parent story");
    const auto image=nested->snapshot()->objects.front().id;
    nested->edit("Nested join",[&](Edit& e) { e.join_tables(inner); });
    require(nested->snapshot()->objects.front().id==image && find_table(*nested->snapshot(),outer).cells[0]==parent_cell,"Nested join lost resource ownership");
    ObjectId adjacent=0;
    nested->edit("Adjacent table",[&](Edit& e) { adjacent=e.insert_table(parent_cell,2,1,2); });
    require(table_join_candidate(*nested->snapshot(),inner)==adjacent,"Directly adjacent tables did not qualify");
    nested->edit("Direct join",[&](Edit& e) { e.join_tables(inner); }); validate_structure(*nested->snapshot());
    require(find_table(*nested->snapshot(),inner).rows==3,"Direct adjacent join lost rows");
    for(int cycle=0;cycle<40;++cycle) {
        const auto shape=topology(nested->snapshot());
        nested->edit("Nested repeated split",[&](Edit& e) { e.split_table(inner,1); });
        const auto divided=topology(nested->snapshot());
        nested->edit("Nested repeated join",[&](Edit& e) { e.join_tables(inner); });
        require(topology(nested->snapshot())==shape && nested->snapshot()->objects.front().id==image,"Nested campaign changed owned content/resources");
        nested->undo(); require(topology(nested->snapshot())==divided,"Nested campaign Undo lost separator");
        nested->redo(); validate_structure(*nested->snapshot());
    }
    Document bounded; ObjectId large=0;
    bounded.edit("Bounded tables",[&](Edit& e) { large=e.insert_table(body_story,1,64,1); e.insert_table(body_story,2,1,1); });
    require(!table_join_candidate(*bounded.snapshot(),large),"Join bypassed the authoring row limit");
    reject(bounded,[&](Edit& e) { e.join_tables(large); },"Oversized join published state");
    // Two tracked editors share sustained merge/split/band/split-table/join edits.
    auto stress=std::make_shared<Document>(); TextEditor a(stress),b(stress);
    const auto tid=a.insert_table(5,3); std::mt19937 random(241205); unsigned splits=0,joins=0,edits=0;
    for(int step=0;step<240;++step) {
        const auto snapshot=stress->snapshot(); const auto grid=find_table(*snapshot,tid); const auto shape=topology(snapshot);
        try {
            stress->edit("Sustained topology",[&](Edit& e) {
                switch(step%6) {
                case 0: { const auto row=1+random()%(grid.rows-1); if(table_split_allowed(grid,row)) { e.split_table(tid,row); ++splits; } break; }
                case 1: if(table_join_candidate(e.state(),tid)) { e.join_tables(tid); ++joins; } break;
                case 2: { const auto r=random()%grid.rows; e.merge_table_cells(tid,{r,0,1,grid.columns}); break; }
                case 3: { const auto cell=grid.cells[random()%grid.cells.size()]; const auto extent=table_cell_address(grid,cell).value(); e.split_table_cell(tid,cell,1,extent.columns); break; }
                case 4: if(grid.rows<8) e.insert_table_row(tid,grid.rows); break;
                case 5: if(grid.rows>2) e.remove_table_row(tid,grid.rows-1); break;
                }
            });
        } catch(const std::invalid_argument&) { require(stress->snapshot()==snapshot,"Rejected stress edit published partial state"); }
        validate_structure(*stress->snapshot());
        if(stress->snapshot()!=snapshot) {
            ++edits; const auto changed=topology(stress->snapshot());
            stress->undo(); require(topology(stress->snapshot())==shape,"Sustained Undo lost exact topology");
            stress->redo(); require(topology(stress->snapshot())==changed,"Sustained Redo lost exact topology");
        }
        const auto& first=find_table(*stress->snapshot(),tid); a.select_cells(tid,first.cells[0],first.cells[0]);
        const auto& last=stress->snapshot()->tables.back(); b.select_cells(last.id,last.cells.back(),last.cells.back());
        require(a.table_selection() && b.table_selection(),"Independent selection failed after sustained topology");
    }
    require(edits>150 && splits>=30 && joins==splits,"Sustained campaign did not cover split/join sufficiently");
    std::cout<<"PASS table split/join, separator contract, references, nested resources and 240-edit history campaign\n";
    return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
