// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include "../ui/native_events.h"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>
using namespace turjan;
using fltk_writer::Fl_Paged_Writer_View;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Settle only this process's owned view/worker. No OS input or clipboard.
void ready(Fl_Paged_Writer_View& view) {
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!view.session()->result() && view.session()->error().empty() && std::chrono::steady_clock::now()<deadline) Fl::wait(.002);
    require(bool(view.session()->result()),"Table control layout failed");view.refresh();Fl::flush();
}
}
// Installed consumer proof: native canvas events, current geometry and model
// histories. All input paths, windows and artifacts belong to this fixture.
int main(int argc,char** argv) {
 try {
    require(argc==3,"Supply pinned font and artifact directory");
    std::ifstream input(argv[1],std::ios::binary);const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    auto document=std::make_shared<Document>();ObjectId table=0;
    document->edit("Table controls fixture",[&](Edit& edit) {
        edit.set_page({7200,12000,600,600,600,600});table=edit.insert_table(body_story,1,3,3);
        const auto cells=find_table(edit.state(),table).cells;
        for(std::size_t n=0;n<cells.size();++n) edit.insert({find_story(edit.state(),cells[n]).blocks.front().id,0},"Cell "+std::to_string(n));
        for(std::size_t row=0;row<3;++row) edit.set_table_row_height(table,row,{RowHeightRule::minimum,720});
    });
    auto session=std::make_shared<LayoutSession>(document,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
    typelior_test::NativeEvents events;Fl_Double_Window window(820,740,"Native table controls");
    auto* view=new Fl_Paged_Writer_View(0,0,820,740,session);window.end();window.resizable(view);window.show();ready(*view);
    auto* canvas=view->child(0);
    auto point=[&](int event,double x,double y) {Fl::e_x=int(std::round(x));Fl::e_y=int(std::round(y));Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;Fl::e_state=event==FL_DRAG ? FL_BUTTON1 : 0;canvas->handle(event);};
    auto click=[&](double x,double y) {point(FL_MOVE,x,y);point(FL_PUSH,x,y);point(FL_RELEASE,x,y);};
    const auto source=document->snapshot();
    const std::filesystem::path output(argv[2]);std::filesystem::create_directories(output);
    for(double zoom:{.75,1.,1.5}) {
        view->zoom(zoom);view->scroll_to(0,0);ready(*view);const auto selection_source=document->snapshot();
        const auto cells=view->layout()->pages[0].cells;const auto first=cells.front();const auto page=view->page_rectangle(0);const double scale=zoom/15.;
        const auto left=page.x+first.left*scale,top=page.y+first.top*scale;
        click(left-11,top-11);require(view->table_selection() && view->table_selection()->kind==TableSelectionKind::table && view->table_selection()->rows==3 && view->table_selection()->columns==3,"Corner handle did not select the complete table");
        point(FL_MOVE,left-4,top+first.height*scale/2);point(FL_PUSH,left-4,top+first.height*scale/2);require(view->table_selection()->kind==TableSelectionKind::rows,"Row gutter selection failed");
        point(FL_DRAG,left-4,page.y+(cells[6].top+cells[6].height/2)*scale);point(FL_RELEASE,left-4,page.y+(cells[6].top+cells[6].height/2)*scale);
        require(view->table_selection()->rows==3 && view->table_selection()->columns==3,"Row gutter drag lost bands");
        point(FL_MOVE,left+first.width*scale/2,top-4);point(FL_PUSH,left+first.width*scale/2,top-4);require(view->table_selection()->kind==TableSelectionKind::columns,"Column gutter selection failed");
        point(FL_DRAG,page.x+(cells[2].left+cells[2].width/2)*scale,top-4);point(FL_RELEASE,page.x+(cells[2].left+cells[2].width/2)*scale,top-4);
        require(view->table_selection()->columns==3,"Column gutter drag lost bands");
        // The narrow inside gutter selects a cell without Ctrl; drag closes a
        // rectangular range while ordinary text clicks keep their caret behavior.
        {
            point(FL_MOVE,left+3.5,top+first.height*scale/2);point(FL_PUSH,left+3.5,top+first.height*scale/2);require(view->table_selection() && view->table_selection()->kind==TableSelectionKind::cells,"Cell inside gutter requires modifiers");
            point(FL_DRAG,page.x+(cells[4].left+cells[4].width/2)*scale,page.y+(cells[4].top+cells[4].height/2)*scale);point(FL_RELEASE,0,0);
            require(view->table_selection()->rows==2 && view->table_selection()->columns==2,"Cell drag did not select a rectangle");
        }
        require(document->snapshot()==selection_source,"Pointer selection changed source/history");
        // Outer insertion gutter is deliberately distinct from selection gutters.
        const auto row_y=page.y+(first.top+first.height)*scale;
        point(FL_MOVE,left-14,row_y);Fl::flush();
        if(zoom==1) {
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h()));
            require(image && !fl_write_png((output/"row-insertion.png").string().c_str(),image.get()),"Cannot capture insertion control");
        }
        click(left-14,row_y);ready(*view);require(find_table(*document->snapshot(),table).rows==4,"Row plus did not insert at the seam");
        require(document->undo(),"Row plus Undo missing");ready(*view);require(find_table(*document->snapshot(),table).cells==find_table(*source,table).cells,"Row plus Undo changed owners");
        const auto restored=view->layout()->pages[0].cells.front();const auto restored_page=view->page_rectangle(0);
        click(restored_page.x+(restored.left+restored.width)*scale,restored_page.y+restored.top*scale-14);ready(*view);
        require(find_table(*document->snapshot(),table).columns==4,"Column plus did not insert at the seam");document->undo();ready(*view);
        view->editable(false);const auto readonly=document->snapshot();click(left-14,row_y);require(document->snapshot()==readonly,"Read-only hover authored an insertion");view->editable(true);
    }
    view->zoom(1);window.size(780,680);Fl::check();ready(*view);
    const auto first=view->layout()->pages[0].cells.front();const auto paper=view->page_rectangle(0);
    bool context=false;view->table_context_menu([&](auto&,const auto& value) {context=value.table==table && value.selection && value.selection->kind==TableSelectionKind::table;});
    Fl::e_x=int(std::round(paper.x+first.left/15.-11));Fl::e_y=int(std::round(paper.y+first.top/15.-11));Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;canvas->handle(FL_PUSH);
    require(context,"Corner context did not retain whole-table source scope");view->table_context_menu({});
    point(FL_PUSH,paper.x+first.left/15.-4,paper.y+(first.top+first.height/2)/15.);
    document->edit("Concurrent change during selection",[&](Edit& edit) {edit.insert({find_story(edit.state(),find_table(edit.state(),table).cells.back()).blocks.front().id,0},"x");});ready(*view);
    const auto settled=view->table_selection();point(FL_DRAG,paper.x+first.left/15.-4,paper.y+(first.top+3*first.height)/15.);point(FL_RELEASE,0,0);
    require(view->table_selection()==settled && view->error().empty(),"Source publication retained an obsolete gutter drag");document->undo();ready(*view);
    document->edit("Merged controls",[&](Edit& edit) {edit.merge_table_cells(table,{0,1,1,2});});ready(*view);
    const auto merged=document->snapshot();
    // Hidden logical separators cannot turn a click above a merged owner into
    // a source insertion. The visible neighboring seam still works normally.
    click(paper.x+(first.left+2*first.width)/15.,paper.y+first.top/15.-14);
    require(document->snapshot()==merged,"Hidden merged separator offered an insertion");
    document->undo();ready(*view);
    // Hovered nested corners resolve the child, while an RTL table retains its
    // physical top-left whole-table handle and logical canonical owner ordering.
    ObjectId nested=0;const auto cell=find_table(*document->snapshot(),table).cells[0];
    document->edit("Nested controls",[&](Edit& edit) {nested=edit.insert_table(cell,1,1,2);});ready(*view);view->zoom(1);view->scroll_to(0,0);ready(*view);
    const auto layout=view->layout();
    for(const auto& box:layout->pages[0].cells) if(box.table==nested) {
        const auto page=view->page_rectangle(0);click(page.x+box.left/15.-11,page.y+box.top/15.-11);
        require(view->table_selection() && view->table_selection()->table==nested,"Nested corner selected its parent");
        click(page.x+(box.left+box.width)/15.,page.y+box.top/15.-14);ready(*view);
        require(find_table(*document->snapshot(),nested).columns==3 && find_table(*document->snapshot(),table).columns==3,"Nested column plus targeted its parent");
        document->undo();ready(*view);point(FL_MOVE,page.x+(box.left+box.width/2)/15.,page.y+(box.top+box.height/2)/15.);break;
    }
    const auto parent_layout=view->layout();
    for(const auto& row:parent_layout->pages[0].rows) if(row.table==table && row.row==0) {
        const auto page=view->page_rectangle(0);click(page.x+row.left/15.-14,page.y+(row.top+row.height)/15.);ready(*view);
        require(find_table(*document->snapshot(),table).rows==4 && find_table(*document->snapshot(),nested).rows==1,"Nested halo stole the parent row insertion");
        document->undo();ready(*view);break;
    }
    document->undo();ready(*view);
    document->edit("RTL controls",[&](Edit& edit) {auto props=find_table(edit.state(),table).properties;props.right_to_left=true;edit.set_table_properties(table,props);});ready(*view);
    double left=1e9,top=1e9;for(const auto& box:view->layout()->pages[0].cells) {left=std::min(left,box.left);top=std::min(top,box.top);}
    const auto page=view->page_rectangle(0);click(page.x+left/15.-11,page.y+top/15.-11);
    require(view->table_selection() && view->table_selection()->table==table && view->table_selection()->columns==3,"RTL corner lost source scope");
    document->undo();ready(*view);require(document->snapshot()->paragraphs==source->paragraphs,"Control campaign changed original source");
    // Word corner semantics: click requests a modeless toolbar; deliberate
    // movement is a private outline until release, with Escape/source guards.
    document->edit("Floating body text",[&](Edit& edit) {
        std::string text;for(int n=0;n<24;++n) text+="Body text wraps beside this real floating table and continues below it. ";
        edit.append_paragraph(text);
    });
    view->scroll_to(0,0);ready(*view);int toolbars=0;
    view->table_toolbar([&](auto&,const auto& context) {require(context.selection && context.selection->kind==TableSelectionKind::table,"Toolbar lacks established table selection");++toolbars;});
    const auto frame=view->layout()->pages[0].rows.front();const auto paper2=view->page_rectangle(0);
    const auto hx=paper2.x+frame.left/15.-11,hy=paper2.y+frame.top/15.-11;
    const auto unchanged=document->snapshot();
    point(FL_MOVE,hx,hy);point(FL_PUSH,hx,hy);point(FL_DRAG,hx+2,hy+2);point(FL_RELEASE,hx+2,hy+2);
    require(toolbars==1 && document->snapshot()==unchanged,"Corner click edited source or failed to request toolbar");
    point(FL_MOVE,hx,hy);point(FL_PUSH,hx,hy);point(FL_DRAG,hx+30,hy+80);
    require(document->snapshot()==unchanged && toolbars==1,"Move preview committed source/opened toolbar");
    Fl::e_keysym=FL_Escape;canvas->handle(FL_KEYDOWN);point(FL_RELEASE,hx+30,hy+80);
    require(document->snapshot()==unchanged && toolbars==1,"Escape did not cancel table movement");
    point(FL_MOVE,hx,hy);point(FL_PUSH,hx,hy);point(FL_DRAG,hx+30,hy+80);point(FL_RELEASE,hx+30,hy+80);ready(*view);
    require(find_table(*document->snapshot(),table).properties.placement.has_value() && toolbars==1,"Handle drag did not create real floating table placement");
    require(find_table(*document->snapshot(),table).cells==find_table(*unchanged,table).cells,"Moving replaced source cell owners");
    require(view->layout()->pages[0].cells.size()==9,"Floating move lost laid-out cells");
    // The opposite square still resizes the real floating table in one Undo.
    const auto floated=document->snapshot();const auto placement=find_table(*floated,table).properties.placement;
    double right=0,bottom=0;for(const auto& row:view->layout()->pages[0].rows) if(row.table==table) {right=std::max(right,row.left+row.width);bottom=std::max(bottom,row.top+row.height);}
    const auto floating_page=view->page_rectangle(0);const auto rx=floating_page.x+right/15.+3,ry=floating_page.y+bottom/15.+3;
    point(FL_MOVE,rx,ry);point(FL_PUSH,rx,ry);point(FL_DRAG,rx-160,ry+20);point(FL_RELEASE,rx-160,ry+20);ready(*view);
    const auto& resized=find_table(*document->snapshot(),table);
    require(document->snapshot()!=floated && resized.properties.placement==placement && resized.column_widths.front()<find_table(*floated,table).column_widths.front(),"Floating resize square lost placement or failed to resize");
    {
        view->redraw();Fl::check();Fl::flush();std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h()));
        require(image && !fl_write_png((output/"floating-table.png").string().c_str(),image.get()),"Cannot capture floating table wrapping");
    }
    document->undo();ready(*view);require(find_table(*document->snapshot(),table).column_widths==find_table(*floated,table).column_widths,"Floating resize Undo changed source widths");
    document->undo();ready(*view);require(!find_table(*document->snapshot(),table).properties.placement,"Move Undo retained floating placement");
    document->edit("Zero cell padding",[&](Edit& edit) {for(auto cell:find_table(edit.state(),table).cells) edit.set_cell_margins(cell,{0,0,0,0});});ready(*view);
    const auto cell0=view->layout()->pages[0].cells.front();const auto page2=view->page_rectangle(0);
    click(page2.x+cell0.left/15.+6,page2.y+(cell0.top+cell0.height)/15.-4);
    require(view->table_selection() && view->table_selection()->kind==TableSelectionKind::cells && view->table_selection()->rows==1 && view->table_selection()->columns==1,"Lower-left cell selector depends on authored padding");
    point(FL_PUSH,page2.x+cell0.left/15.+6,page2.y+(cell0.top+cell0.height)/15.-4);
    const auto target=view->layout()->pages[0].cells[4];point(FL_DRAG,page2.x+(target.left+target.width/2)/15.,page2.y+(target.top+target.height/2)/15.);point(FL_RELEASE,0,0);
    require(view->table_selection()->rows==2 && view->table_selection()->columns==2,"Lower-left cell drag did not extend rectangular selection");
    document->undo();ready(*view);
    view->editable(false);const auto readonly=document->snapshot();point(FL_MOVE,hx,hy);point(FL_PUSH,hx,hy);point(FL_DRAG,hx+30,hy+80);point(FL_RELEASE,hx+30,hy+80);
    require(document->snapshot()==readonly,"Read-only handle drag changed placement");view->editable(true);
    view->table_toolbar({});
    window.hide();std::cout<<"PASS native table handles, cell/band drag, seam insertion, nested/RTL ownership and Undo\n";
 }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
