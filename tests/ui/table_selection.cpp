// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include "native_events.h"
#include <fltk_utils/optional_number.h>
#include <fltk_utils/modeless_popup.h>
#include <fltk_tristate_check_button.h>
#include <fltk_ribbon/ribbon.h>
#include <fltk_colorchooser/color_chooser.h>
#include <FL/Fl.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool v,const char* m) { if(!v) throw std::runtime_error(m); }
Fl_Widget* control(Fl_Group& group,const char* label) {
    for(int i=0;i<group.children();++i) {
        auto* child=group.child(i);
        if((child->tooltip() && std::string_view(child->tooltip())==label) || (child->label() && std::string_view(child->label())==label && (!child->as_group() || dynamic_cast<fltk_utils::OptionalNumber*>(child)))) return child;
        if(auto* nested=child->as_group()) if(auto* found=control(*nested,label)) return found;
    }
    return nullptr;
}
}
// Test-owned model, windows, modal drafts and event globals only; no OS clipboard.
void Application::test_table_selection(const char* capture) {
    (void)capture;
#ifdef TYPELIOR_PAGED_PREVIEW
    auto wait=[&] {
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        while(!session_->result() && session_->error().empty() && std::chrono::steady_clock::now()<until) Fl::wait(.01);
        active_->refresh(); require(bool(active_->layout()),"Grid fixture layout did not publish");
    };
    const auto old=active_->selection(); const auto state=document_->snapshot();
    const auto id=find_story(*state,paragraph_story(*state,active_->selected_paragraph())).owner;
    const auto table=find_table(*state,id);
    execute(select_row); require(active_->table_selection()->rows==1 && active_->table_selection()->columns==2,"Row ribbon selection failed");
    execute(select_column); require(active_->table_selection()->rows==2 && active_->table_selection()->columns==1,"Column ribbon selection failed");
    execute(select_table_all); require(active_->table_selection()->rows==2 && active_->editor().selected_text().find('\t')!=std::string::npos,"Whole-table selection/copy failed");
    require(std::string(table_delete_menu_->text(0)).find("(2)")!=std::string::npos && std::string(table_delete_menu_->text(1)).find("(2)")!=std::string::npos,"Deletion dropdown lost selected row/column counts");
    for(const auto& [index,name]:menu_ids_) if(name=="Delete &row" || name=="Delete &column") require(std::string(menu_->text(index)).find("(2)")!=std::string::npos && !(menu_->menu()[index].flags&FL_MENU_INACTIVE),"Menubar deletion scope differs from ribbon");
    require(document_->snapshot()==state,"Structural selection authored a revision");
    // The compact selection menu uses real native item callbacks; all four
    // scopes still share the unchanged canonical command path.
    auto* select_menu=dynamic_cast<Fl_Menu_Button*>(control(*ribbon_,"Table selection options"));
    require(select_menu && select_menu->size()==5,"Ribbon selection dropdown is missing scopes");
    const TableSelectionKind scopes[]{TableSelectionKind::cells,TableSelectionKind::rows,TableSelectionKind::columns,TableSelectionKind::table};
    for(int choice=0;choice<4;++choice) {
        select_menu->value(choice); select_menu->menu()[choice].do_callback(select_menu);
        require(active_->table_selection() && active_->table_selection()->kind==scopes[choice] && document_->snapshot()==state,"Ribbon selection dropdown mapped to the wrong scope or edited content");
    }
    // Both primary menu buttons open choices without selecting/deleting by
    // default. Exercise the real popup grab and Escape rather than a mock menu.
    struct MenuCancel {
        bool seen=false; const char* capture; const char* suffix;
        static void cancel(void* data) {
            auto& probe=*static_cast<MenuCancel*>(data); auto* popup=Fl::grab();
            if(!popup) { Fl::repeat_timeout(.02,cancel,data); return; }
            probe.seen=true;
#ifdef TYPELIOR_TEST_CAPTURE
            if(probe.capture) {
                popup->redraw(); Fl::flush();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h()));
                require(image && !fl_write_png((std::string(probe.capture)+probe.suffix).c_str(),image.get()),"Cannot capture ribbon popup");
            }
#endif
            const auto key=Fl::e_keysym; Fl::e_keysym=FL_Escape; popup->handle(FL_KEYDOWN); Fl::e_keysym=key;
            Fl::repeat_timeout(.03,cancel,data);
        }
    };
    auto* previous_page=ribbon_->selected(); ribbon_->select(*table_page_); Fl::check();
    for(auto command:{table_select_menu,table_delete_menu}) {
        MenuCancel probe{false,capture,command==table_select_menu ? ".ribbon-select-menu.png" : ".ribbon-delete-menu.png"};
        Fl::add_timeout(.02,MenuCancel::cancel,&probe); execute(command); Fl::remove_timeout(MenuCancel::cancel,&probe);
        require(probe.seen && document_->snapshot()==state,"Ribbon menu opening/Cancel changed the document");
    }
    ribbon_->select(*previous_page); Fl::check();
#ifdef TYPELIOR_TEST_CAPTURE
    if(capture) {
        Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
        require(image && !fl_write_png((std::string(capture)+".grid-selection.png").c_str(),image.get()),"Cannot capture structural selection");
    }
#endif
    // Replacement menu hooks receive identity and the retained structural range.
    auto* canvas=active_->child(0); const auto cell=active_->layout()->pages[0].cells[0]; const auto rect=active_->page_rectangle(0);
    const int x=static_cast<int>(std::round(rect.x+(cell.left+cell.padding)*active_->zoom()/15));
    const int y=static_cast<int>(std::round(rect.y+(cell.top+cell.height/2)*active_->zoom()/15));
    const int ox=Fl::e_x,oy=Fl::e_y,okey=Fl::e_keysym,ostate=Fl::e_state;
    const int root_x=Fl::e_x_root,root_y=Fl::e_y_root;
    auto click=[&](int px,int py) {
        Fl::e_x=px; Fl::e_y=py; Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=0;
        canvas->handle(FL_PUSH); canvas->handle(FL_RELEASE);
    };
    const int left=static_cast<int>(std::round(rect.x+cell.left*active_->zoom()/15));
    const int top=static_cast<int>(std::round(rect.y+cell.top*active_->zoom()/15));
    click(left-4,y); require(active_->table_selection() && active_->table_selection()->kind==TableSelectionKind::rows,"Left gutter did not select a row");
    click(x,top-4); require(active_->table_selection() && active_->table_selection()->kind==TableSelectionKind::columns,"Top gutter did not select a column");
    click(left-4,top-4); require(active_->table_selection() && active_->table_selection()->kind==TableSelectionKind::table,"Corner gutter did not select the table");
    bool called=false; int keyboard_x=0,keyboard_y=0;
    active_->table_context_menu([&](auto&,const auto& context) {
        called=context.table==id && context.selection && context.selection->rows==2;
        keyboard_x=context.x; keyboard_y=context.y;
    });
    Fl::e_x=x; Fl::e_y=y; Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE; Fl::e_state=0; canvas->handle(FL_PUSH);
    require(called && document_->snapshot()==state,"Replaceable table context lost selection or edited state");
    require(keyboard_x==x && keyboard_y==y,"Mouse context coordinates changed before reaching the host");
    called=false; Fl::e_keysym=FL_Menu; canvas->handle(FL_KEYDOWN);
    require(called && document_->snapshot()==state,"Keyboard table context lost the selection");
    Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;
    configure_table_context(*active_);
    struct Menu {
        bool seen=false,primed=false; const char* capture;
        int x,y; bool dark,keyboard;
        static void cancel(void* data) {
            auto& m=*static_cast<Menu*>(data); auto* popup=Fl::grab();
            if(!popup) { Fl::repeat_timeout(.02,cancel,data); return; }
            Fl::check();
            if(!m.primed) { m.primed=true; Fl::repeat_timeout(.03,cancel,data); return; }
            require(std::abs(popup->x_root()-m.x)<=3 && std::abs(popup->y_root()-m.y)<=3,"Table context popup is offset from its cursor/caret anchor");
            require(Fl::menu_linespacing()==10 && popup->h()>=264,"Table menu lost shared native row spacing");
#ifdef TYPELIOR_TEST_CAPTURE
            if(!m.seen && m.capture) {
                Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h()));
                const auto suffix=m.dark ? ".table-context-dark" : ".table-context-light";
                require(image && !fl_write_png((std::string(m.capture)+suffix+(m.keyboard ? "-keyboard.png" : ".png")).c_str(),image.get()),"Cannot capture actual table menu");
            }
#endif
            m.seen=true; const auto key=Fl::e_keysym; Fl::e_keysym=FL_Escape; popup->handle(FL_KEYDOWN); Fl::e_keysym=key;
            Fl::repeat_timeout(.03,cancel,data);
        }
    };
    const int window_x=window_.x(),window_y=window_.y();
    int work_x,work_y,work_w,work_h; Fl::screen_work_area(work_x,work_y,work_w,work_h,window_.screen_num());
    window_.position(work_x+32,work_y+32); Fl::check();
    const auto previous_language=std::string(presentation_.language()); presentation_.language("nl");
    require(presentation_.tr("Distribute columns")=="Kolommen gelijkmatig verdelen","Dutch table distribution label missing");
    for(bool dark:{false,true}) {
        theme(dark); Fl::check();
        FLTK_Css_Node node; node.type="menu";
        const auto style=presentation_.stylesheet().style(node);
        require(style.menu_horizontal_padding==8 && style.menu_line_spacing==10,"Typelior did not inherit fltk-css standard menu metrics");
        for(bool keyboard:{false,true}) {
            Fl::e_x=x; Fl::e_y=y; Fl::e_x_root=window_.x_root()+x; Fl::e_y_root=window_.y_root()+y;
            Fl::e_keysym=keyboard ? FL_Menu : FL_Button+FL_RIGHT_MOUSE; Fl::e_state=0;
            Menu menu{false,false,capture,window_.x_root()+(keyboard ? keyboard_x : x),window_.y_root()+(keyboard ? keyboard_y : y),dark,keyboard};
            Fl::add_timeout(.03,Menu::cancel,&menu); canvas->handle(keyboard ? FL_KEYDOWN : FL_PUSH); Fl::remove_timeout(Menu::cancel,&menu);
            require(menu.seen && document_->snapshot()==state && active_->table_selection(),"Actual context Cancel changed the grid");
        }
    }
    presentation_.language(previous_language); theme(false); window_.position(window_x,window_y); Fl::check();
    Fl::e_x=ox; Fl::e_y=oy; Fl::e_keysym=okey; Fl::e_state=ostate;
    Fl::e_x_root=root_x; Fl::e_y_root=root_y;
    const auto selected=active_->editor().selected_paragraphs();
    execute(align_center); wait();
    for(auto paragraph:selected) require(find_paragraph(*document_->snapshot(),paragraph).style.layout.alignment==Alignment::center,"Host alignment affected only part of the selected grid");
    document_->undo(); wait();
    for(auto paragraph:selected) require(find_paragraph(*document_->snapshot(),paragraph).style.layout==find_paragraph(*state,paragraph).style.layout,"Grid alignment Undo lost original paragraph properties");
    const auto previous_bold=active_->editor().character_format().bold;
    execute(bold); wait();
    require(active_->editor().character_format().bold==!previous_bold.value_or(false),"Host character formatting did not cover the selected grid");
    document_->undo(); wait();
    active_->clear_table_selection(); active_->select(old);
    struct Probe { bool accept; const char* capture; } probe{true,capture};
    auto properties_action=[](void* data) {
        auto& p=*static_cast<Probe*>(data); auto* modal=Fl::modal(); require(modal,"Table properties modal missing");
        auto* title=dynamic_cast<Fl_Input*>(control(*modal,"Title")); require(title,"Alternative title field missing"); title->value(p.accept ? "Accessible table" : "Cancelled title");
        auto* automatic=dynamic_cast<Fl_Check_Button*>(control(*modal,"Automatic width")); require(automatic,"Table automatic-width checkbox missing"); automatic->value(0); automatic->do_callback();
        auto* total=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Preferred width (cm)")); require(total,"Preferred width control missing"); total->value(10); total->do_callback();
        auto* alignment=dynamic_cast<Fl_Choice*>(control(*modal,"Alignment")); require(alignment,"Table alignment missing"); alignment->value(2); alignment->do_callback();
        auto* rule=dynamic_cast<Fl_Choice*>(control(*modal,"Row height")); require(rule,"Row height rule missing"); rule->value(1); rule->do_callback();
        auto* height=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Height (cm)")); require(height,"Row height field missing"); height->value(1.5); height->do_callback();
        require(height->input().active_r() && Fl::get_color(height->input().textcolor())==Fl::get_color(modal->labelcolor()),"Enabled row height input retained disabled theme paint");
        auto* split=dynamic_cast<Fl_Tristate_Check_Button*>(control(*modal,"Allow row to split across pages")); require(split,"Row split checkbox missing"); split->state(Fl_Tristate_Check_Button::State::on); split->do_callback();
        auto* headers=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Repeat the first N rows on following pages. Zero disables repetition.")); require(headers,"Header count field missing"); headers->value(1);
        auto* keep=dynamic_cast<Fl_Check_Button*>(control(*modal,"Move the whole table to the next page if it fits there. Larger tables may span pages.")); require(keep,"Keep table checkbox missing"); keep->value(1);
        auto* middle=dynamic_cast<Fl_Button*>(control(*modal,"Middle")); require(middle,"Cell vertical alignment control missing"); middle->value(1); middle->do_callback();
#ifdef TYPELIOR_TEST_CAPTURE
        if(p.capture) for(int i=0;i<modal->children();++i) if(auto* tabs=dynamic_cast<Fl_Tabs*>(modal->child(i)))
            for(int page=0;page<tabs->children();++page) {
                tabs->value(tabs->child(page)); Fl::check(); modal->redraw(); Fl::flush();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                require(image && !fl_write_png((std::string(p.capture)+".table-properties-"+std::to_string(page)+".png").c_str(),image.get()),"Cannot capture table properties");
            }
#endif
        auto* finish=control(*modal,p.accept ? "OK" : "Cancel"); require(finish,"Table properties decision missing"); finish->do_callback();
    };
    Fl::add_timeout(.02,properties_action,&probe); execute(table_properties); Fl::remove_timeout(properties_action,&probe); wait();
    require(find_table(*document_->snapshot(),id).properties.title=="Accessible table" && find_table(*document_->snapshot(),id).properties.alignment==TableAlignment::right,"Table Properties OK did not author metadata/alignment");
    const auto edited=find_table(*document_->snapshot(),id);
    require(edited.column_widths.size()==2 && std::abs(edited.column_widths[0]+edited.column_widths[1]-std::llround(10*1440./2.54))<=1,"Preferred physical table width did not match the dialog");
    require(active_->editor().row_height()==TableRowHeight{RowHeightRule::minimum,static_cast<Twips>(std::llround(1.5*1440./2.54)),true},"Row Properties OK lost height");
    require(active_->editor().cell_vertical_alignment()==CellVerticalAlignment::center,"Cell property OK did not author vertical alignment");
    require(find_table(*document_->snapshot(),id).header_rows==1,"Row property OK lost repeating headers");
    require(find_table(*document_->snapshot(),id).properties.keep_together,"Table property OK lost keep-together rule");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).properties==table.properties && find_table(*document_->snapshot(),id).column_widths==table.column_widths,"Table Properties did not undo as one command");
    require(active_->editor().cell_vertical_alignment()==CellVerticalAlignment::top,"Cell properties did not share the dialog Undo");
    require(find_table(*document_->snapshot(),id).row_heights.empty(),"Row properties did not share dialog Undo");
    require(!find_table(*document_->snapshot(),id).header_rows,"Header count did not share property Undo");
    const auto cancel_state=document_->snapshot(); probe.accept=false; probe.capture=nullptr;
    Fl::add_timeout(.02,properties_action,&probe); execute(table_properties); Fl::remove_timeout(properties_action,&probe);
    require(document_->snapshot()==cancel_state,"Table Properties Cancel edited the document");
    struct CellWidthProbe {
        bool accept; double value; bool percent=false,clear=false;
        static void choose(void* data) {
            auto& probe=*static_cast<CellWidthProbe*>(data); auto* modal=Fl::modal(); require(modal,"Cell width modal missing");
            auto* width=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Preferred cell width")); require(width,"Cell preferred width missing");
            auto* units=dynamic_cast<Fl_Choice*>(control(*modal,"Cell width units")); require(units && units->value()==0,"Cell width must default to centimetres");
            if(probe.percent) { units->value(1); units->do_callback(); }
            width->value(probe.value); width->do_callback();
            if(probe.clear) { width->value(std::nullopt); width->do_callback(); }
            auto* finish=control(*modal,probe.accept ? "OK" : "Cancel"); require(finish,"Cell decision missing"); finish->do_callback();
        }
    } cell_width_probe{true,3.0};
    const auto before_cell_width=document_->snapshot();
    Fl::add_timeout(.02,CellWidthProbe::choose,&cell_width_probe); execute(cell_properties); Fl::remove_timeout(CellWidthProbe::choose,&cell_width_probe); wait();
    const auto address=table_cell_address(find_table(*document_->snapshot(),id),paragraph_story(*document_->snapshot(),active_->selected_paragraph())).value();
    require(std::abs(find_table(*document_->snapshot(),id).column_widths[address.column]-std::llround(3*1440./2.54))<=1,"Cell width did not change its shared grid column");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).column_widths==find_table(*before_cell_width,id).column_widths,"Cell width Undo lost original automatic widths");
    cell_width_probe.accept=false;
    const auto before_cell_cancel=document_->snapshot();
    Fl::add_timeout(.02,CellWidthProbe::choose,&cell_width_probe); execute(cell_properties); Fl::remove_timeout(CellWidthProbe::choose,&cell_width_probe);
    require(document_->snapshot()==before_cell_cancel,"Cell width Cancel published a draft");
    // Cell margins are reachable directly, with visible inheritance and private
    // drafts. A one-side edit freezes every other effective table default.
    const auto before_margin_selection=active_->selection();
    active_->select_cells(id,table.cells[0],table.cells[0]);
    document_->edit("Inline margin fixture",[&](Edit& edit) {
        auto props=find_table(edit.state(),id).properties;props.cell_margins={60,170,90,150};edit.set_table_properties(id,props);
        auto options=find_story(edit.state(),table.cells[0]).cell_options;options.inherit_margins=true;edit.set_cell_options(table.cells[0],options);
    });wait();
    struct InlineMargins {
        Application* app;Snapshot before;bool accept=true;const char* capture;bool mixed=false;
        static void choose(void* data) {
            auto& probe=*static_cast<InlineMargins*>(data);auto* modal=Fl::modal();require(modal,"Cell margins dialog missing");
            auto* inherit=dynamic_cast<Fl_Tristate_Check_Button*>(control(*modal,"Same margins as the whole table"));
            auto* top=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Top (cm)"));
            require(inherit && inherit->visible_r() && inherit->state()==(probe.mixed ? Fl_Tristate_Check_Button::State::mixed : Fl_Tristate_Check_Button::State::on) && top && (top->active()!=0)==probe.mixed,"Visible margin inheritance/mixed controls are inconsistent");
            if(!probe.mixed) {inherit->state(Fl_Tristate_Check_Button::State::off);inherit->do_callback();}
            require(top->active(),"Inline inheritance checkbox did not activate cell margins");
            top->value(.4);top->do_callback();
            require(inherit->state()==Fl_Tristate_Check_Button::State::off,"An explicit mixed-margin edit left inheritance enabled");
            require(probe.app->document_->snapshot()==probe.before,"Cell margin draft published before OK");
#ifdef TYPELIOR_TEST_CAPTURE
            if(probe.capture) {modal->redraw();Fl::check();Fl::flush();std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));require(image && !fl_write_png((std::string(probe.capture)+".cell-margins.png").c_str(),image.get()),"Cannot capture direct cell margins");}
#endif
            control(*modal,probe.accept ? "OK" : "Cancel")->do_callback();
        }
    } inline_margins{this,document_->snapshot(),true,capture};
    Fl::add_timeout(.02,InlineMargins::choose,&inline_margins);execute(cell_properties);Fl::remove_timeout(InlineMargins::choose,&inline_margins);wait();
    const auto& explicit_margin=find_story(*document_->snapshot(),table.cells[0]);
    require(!explicit_margin.cell_options.inherit_margins && explicit_margin.margins==CellMargins{static_cast<Twips>(std::llround(.4*1440./2.54)),170,90,150},"Direct margin edit lost unchanged effective sides");
    require(find_story(*document_->snapshot(),table.cells[1]).margins==find_story(*inline_margins.before,table.cells[1]).margins && find_story(*document_->snapshot(),table.cells[1]).cell_options==find_story(*inline_margins.before,table.cells[1]).cell_options,"Direct margin edit changed an unselected cell");
    document_->undo();wait();inline_margins.before=document_->snapshot();inline_margins.accept=false;
    Fl::add_timeout(.02,InlineMargins::choose,&inline_margins);execute(cell_properties);Fl::remove_timeout(InlineMargins::choose,&inline_margins);
    require(document_->snapshot()==inline_margins.before,"Cell margin Cancel published a draft");
    document_->undo();wait();
    document_->edit("Mixed margin fixture",[&](Edit& edit) {
        auto props=find_table(edit.state(),id).properties;props.cell_margins={60,170,90,150};edit.set_table_properties(id,props);
        auto options=find_story(edit.state(),table.cells[0]).cell_options;options.inherit_margins=true;edit.set_cell_options(table.cells[0],options);
        edit.set_cell_margins(table.cells[1],{110,300,70,160});
    });wait();active_->select_cells(id,table.cells[0],table.cells[1]);
    inline_margins.before=document_->snapshot();inline_margins.accept=true;inline_margins.mixed=true;
    Fl::add_timeout(.02,InlineMargins::choose,&inline_margins);execute(cell_properties);Fl::remove_timeout(InlineMargins::choose,&inline_margins);wait();
    require(find_story(*document_->snapshot(),table.cells[0]).margins==CellMargins{static_cast<Twips>(std::llround(.4*1440./2.54)),170,90,150} && find_story(*document_->snapshot(),table.cells[1]).margins==CellMargins{static_cast<Twips>(std::llround(.4*1440./2.54)),300,70,160},"Mixed cell margin edit did not preserve each unchanged side");
    document_->undo();wait();document_->undo();wait();
    active_->clear_table_selection();active_->select(before_margin_selection);
    struct OptionsProbe {
        Application* app; Snapshot before; bool accept; const char* capture;
        static void child_options(void*) {
            auto* modal=Fl::modal(); require(modal && std::string_view(modal->label())=="Cell options","Cell options child modal missing");
            for(const auto& item:std::array<std::pair<const char*,bool>,3>{{{"Wrap text",false},{"Fit text",true},{"Same margins as the whole table",false}}}) {
                auto* field=dynamic_cast<Fl_Tristate_Check_Button*>(control(*modal,item.first)); require(field,"Cell option checkbox missing");
                field->state(item.second ? Fl_Tristate_Check_Button::State::on : Fl_Tristate_Check_Button::State::off);
            }
            control(*modal,"OK")->do_callback();
        }
        static void child_defaults(void*) {
            auto* modal=Fl::modal(); require(modal && std::string_view(modal->label())=="Default cell margins","Default margins child modal missing");
            for(auto label:{"Top (cm)","Right (cm)","Bottom (cm)","Left (cm)"}) {
                auto* field=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,label)); require(field,"Default margin input missing"); field->value(.3);
            }
            control(*modal,"OK")->do_callback();
        }
        static void choose(void* data) {
            auto& p=*static_cast<OptionsProbe*>(data); auto* modal=Fl::modal(); require(modal,"Cell option outer modal missing");
            Fl::add_timeout(.02,child_options); control(*modal,"Options...")->do_callback(); Fl::remove_timeout(child_options);
            require(p.app->document_->snapshot()==p.before,"Child Cell options published before outer OK");
            Fl::add_timeout(.02,child_defaults); control(*modal,"Default cell margins...")->do_callback(); Fl::remove_timeout(child_defaults);
            auto* top=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Top (cm)")); require(top && top->active(),"Explicit cell margins did not activate"); top->value(.6); top->do_callback();
#ifdef TYPELIOR_TEST_CAPTURE
            if(p.capture) { modal->redraw(); Fl::check(); Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h())); require(image && !fl_write_png((std::string(p.capture)+".cell-options-parent.png").c_str(),image.get()),"Cannot capture cell options parent"); }
#endif
            control(*modal,p.accept ? "OK" : "Cancel")->do_callback();
        }
    } options_probe{this,document_->snapshot(),true,capture};
    const auto option_owner=paragraph_story(*document_->snapshot(),active_->selected_paragraph());
    Fl::add_timeout(.02,OptionsProbe::choose,&options_probe); execute(cell_properties); Fl::remove_timeout(OptionsProbe::choose,&options_probe); wait();
    const auto option_state=document_->snapshot();
    require(find_story(*option_state,option_owner).cell_options==CellOptions{false,true,false},"Cell options did not reach canonical owner");
    require(find_story(*option_state,option_owner).margins.right==find_story(*options_probe.before,option_owner).margins.right,"A later default-margin edit changed an already opted-out cell side");
    require(find_story(*option_state,option_owner).margins.top==static_cast<Twips>(std::llround(.6*1440./2.54)) && find_table(*option_state,id).properties.cell_margins.top==static_cast<Twips>(std::llround(.3*1440./2.54)),"Explicit and default cell margins were confused");
    document_->undo(); wait(); require(find_story(*document_->snapshot(),option_owner).cell_options==find_story(*options_probe.before,option_owner).cell_options && find_table(*document_->snapshot(),id).properties==find_table(*options_probe.before,id).properties,"Cell option/default margins did not share one Undo");
    options_probe.before=document_->snapshot(); options_probe.accept=false;
    Fl::add_timeout(.02,OptionsProbe::choose,&options_probe); execute(cell_properties); Fl::remove_timeout(OptionsProbe::choose,&options_probe);
    require(document_->snapshot()==options_probe.before,"Outer Cancel published accepted child-option drafts");
    cell_width_probe.accept=true; cell_width_probe.clear=true;
    const auto before_cleared_width=document_->snapshot();
    Fl::add_timeout(.02,CellWidthProbe::choose,&cell_width_probe); execute(cell_properties); Fl::remove_timeout(CellWidthProbe::choose,&cell_width_probe);
    require(document_->snapshot()==before_cleared_width,"Clearing a cell width request changed the original automatic grid");
    cell_width_probe.clear=false;
    cell_width_probe.accept=true; cell_width_probe.value=40; cell_width_probe.percent=true;
    const auto before_percent=document_->snapshot(); double table_extent=0;
    for(const auto& row:active_->layout()->pages[0].rows) if(row.table==id) { table_extent=row.width; break; }
    Fl::add_timeout(.02,CellWidthProbe::choose,&cell_width_probe); execute(cell_properties); Fl::remove_timeout(CellWidthProbe::choose,&cell_width_probe); wait();
    const auto percent_widths=find_table(*document_->snapshot(),id).column_widths;
    require(std::abs(percent_widths[address.column]-std::llround(table_extent*.4))<=1 && std::abs(percent_widths[0]+percent_widths[1]-table_extent)<=1,"Cell percent width failed to retain table extent");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).column_widths==find_table(*before_percent,id).column_widths,"Cell percent Undo changed source widths");
    // Repeated headers/row parts are physical occurrences, never extra columns.
    document_->edit("Property extent over repeated headers",[&](Edit& edit) {
        edit.set_table_header_rows(id,1); edit.set_table_row_height(id,0,{RowHeightRule::exact,600});
        edit.set_table_row_height(id,1,{RowHeightRule::minimum,30000,true});
    }); wait(); require(active_->layout()->pages.size()>1,"Repeated property-width fixture did not span pages");
    struct ExtentProbe {
        double expected;
        static void cancel(void* data) {
            auto& probe=*static_cast<ExtentProbe*>(data); auto* modal=Fl::modal(); require(modal,"Repeated header properties missing");
            auto* total=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Preferred width (cm)")); require(total && total->value(),"Repeated header total width missing");
            require(std::abs(*total->value()*1440./2.54-probe.expected)<4,"Repeated headers multiplied the property table width");
            auto* cancel=control(*modal,"Cancel"); require(cancel,"Extent Cancel missing"); cancel->do_callback();
        }
    } extent_probe{table_extent};
    const auto extent_snapshot=document_->snapshot();
    Fl::add_timeout(.02,ExtentProbe::cancel,&extent_probe); execute(table_properties); Fl::remove_timeout(ExtentProbe::cancel,&extent_probe);
    require(document_->snapshot()==extent_snapshot,"Repeated header property Cancel changed source");
    document_->undo(); wait();
    document_->edit("Pending geometry probe",[&](Edit& edit) { edit.insert({old.last.position.paragraph,0},"x"); });
    const auto pending=document_->snapshot(); require(!active_->layout(),"Geometry probe unexpectedly retained current layout");
    execute(distribute_columns); require(document_->snapshot()==pending,"Pending geometry distribution changed the document");
    document_->undo(); wait();
    // Actual merge/split commands, current geometry, read-only and modal Cancel.
    active_->select_cells(id,table.cells[0],table.cells[1]); execute(cells_merge); wait();
    require(find_table(*document_->snapshot(),id).cells.size()==3 && active_->layout()->pages[0].cells[0].columns==2,"Native merge did not author/show spanning geometry");
    auto merge_state=document_->snapshot();
    const auto merged_width=active_->layout()->pages[0].cells[0].width;
    const auto bottom=active_->layout()->pages[0].cells[1]; const auto page=active_->page_rectangle(0);
    const int edge=static_cast<int>(std::round(page.x+(bottom.left+bottom.width)*active_->zoom()/15));
    const int middle=static_cast<int>(std::round(page.y+(bottom.top+bottom.height/2)*active_->zoom()/15));
    Fl::e_x=edge; Fl::e_y=middle; Fl::e_keysym=FL_Button+FL_LEFT_MOUSE; Fl::e_state=FL_BUTTON1; canvas->handle(FL_PUSH);
    Fl::e_x=edge+8; canvas->handle(FL_DRAG);
    require(document_->snapshot()==merge_state,"Spanning separator drag authored before release");
    Fl::e_state=0; canvas->handle(FL_RELEASE); wait();
    require(find_table(*document_->snapshot(),id).column_widths.size()==2 && active_->layout()->pages[0].cells[0].width==merged_width,"Separator failed to resolve unit columns beneath spanning owners");
    document_->undo(); wait(); merge_state=document_->snapshot();
    Fl::e_x=ox; Fl::e_y=oy; Fl::e_keysym=okey; Fl::e_state=ostate;
    active_->editable(false); bool readonly=false;
    try { active_->merge_cells(); } catch(const std::logic_error&) { readonly=true; }
    require(readonly && document_->snapshot()==merge_state,"Read-only merge authored state"); active_->editable(true);
#ifdef TYPELIOR_TEST_CAPTURE
    if(capture) { Fl::check(); window_.redraw(); Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h())); require(image && !fl_write_png((std::string(capture)+".merged-table.png").c_str(),image.get()),"Cannot capture merged table"); }
#endif
    bool split_accept=false;
    auto split_action=[](void* data) {
        auto* modal=Fl::modal(); require(modal,"Split modal missing");
        auto* columns=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Columns")); require(columns,"Split dimensions missing"); columns->value(2);
        auto* finish=control(*modal,*static_cast<bool*>(data) ? "OK" : "Cancel"); require(finish,"Split decision missing"); finish->do_callback();
    };
    Fl::add_timeout(.02,split_action,&split_accept); execute(cells_split); Fl::remove_timeout(split_action,&split_accept);
    require(document_->snapshot()==merge_state,"Split Cancel authored data");
    split_accept=true; Fl::add_timeout(.02,split_action,&split_accept); execute(cells_split); Fl::remove_timeout(split_action,&split_accept); wait();
    require(find_table(*document_->snapshot(),id).cells.size()==4,"Native split did not restore separate owners");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).cells.size()==3,"Split Undo lost the merged cell");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).cells==table.cells,"Merge Undo lost original table owners");
    // Two actual views share topology/history through repeated split/join and
    // band edits. No clipboard or application windows outside this fixture.
    auto* previous_active=active_; const auto windows_before=extra_windows_.size();
    new_window(); auto* second_view=extra_windows_.back().view; active_=previous_active;
    second_view->callback(static_cast<Fl_Callback*>(nullptr));
    require(extra_windows_.size()==windows_before+1,"Shared topology test window missing");
    second_view->select_cells(id,table.cells[2],table.cells[3]);
    for(int cycle=0;cycle<6;++cycle) {
        active_->select_cells(id,table.cells[2],table.cells[3]);
        execute(table_split); wait();
        const auto lower=find_story(*document_->snapshot(),table.cells[2]).owner;
        require(lower!=id && second_view->table_selection() && second_view->table_selection()->table==lower,"Shared view did not follow split table");
        require(table_join_candidate(*document_->snapshot(),id)==lower,"Native split did not create joinable tables");
        active_->editable(false); const auto readonly_state=document_->snapshot(); bool split_readonly=false;
        try { active_->split_table(); } catch(const std::logic_error&) { split_readonly=true; }
        require(split_readonly && document_->snapshot()==readonly_state,"Readonly split table authored state");
        bool join_readonly=false; try { active_->join_table(); } catch(const std::logic_error&) { join_readonly=true; }
        require(join_readonly && document_->snapshot()==readonly_state,"Readonly join table authored state"); active_->editable(true);
        active_->select_cells(id,table.cells[0],table.cells[0]);
        require(table_join_menu_->active_r(),"Join arrow is inaccessible while primary row-one split is disabled");
        table_join_menu_->value(0); table_join_menu_->menu()[0].do_callback(table_join_menu_); wait();
        require(find_table(*document_->snapshot(),id).cells==table.cells && second_view->table_selection()->table==id,"Native join lost owners or independent view selection");
        document_->undo(); wait(); require(second_view->table_selection()->table==lower,"Join Undo lost lower table selection");
        document_->redo(); wait(); require(second_view->table_selection()->table==id,"Join Redo lost shared selection");
        execute(row_below); wait(); execute(row_remove); wait();
        // Remove the just inserted row, then undo both band operations: the
        // split/join result must remain available for the next cycle.
        document_->undo(); document_->undo(); wait();
        require(find_table(*document_->snapshot(),id).cells==table.cells,"Split/join followed by bands corrupted coverage");
    }
    ObjectId nested_id=0;
    document_->edit("Native nested topology fixture",[&](Edit& edit) {
        nested_id=edit.insert_table(table.cells[0],0,2,2);
        edit.merge_table_cells(nested_id,{0,0,1,2});
    }); wait();
    const auto nested_table=find_table(*document_->snapshot(),nested_id);
    second_view->select_cells(nested_id,nested_table.cells.back(),nested_table.cells.back());
    for(int cycle=0;cycle<3;++cycle) {
        active_->select_cells(nested_id,nested_table.cells.back(),nested_table.cells.back());
        execute(table_split); wait();
        const auto lower=find_story(*document_->snapshot(),nested_table.cells.back()).owner;
        require(lower!=nested_id && second_view->table_selection()->table==lower,"Nested native split lost independent view ownership");
        active_->select_cells(nested_id,nested_table.cells[0],nested_table.cells[0]);
        require(table_join_menu_->active_r(),"Nested join options are inaccessible");
        table_join_menu_->value(0); table_join_menu_->menu()[0].do_callback(table_join_menu_); wait();
        require(find_table(*document_->snapshot(),nested_id).cells==nested_table.cells && second_view->table_selection()->table==nested_id,"Nested native join changed cell owners");
    }
    for(int edits=0;edits<7;++edits) document_->undo(); wait();
    require(find_table(*document_->snapshot(),id).cells==table.cells,"Nested native campaign Undo lost outer table");
    extra_windows_.back().window->hide(); extra_windows_.pop_back(); active_=previous_active;
    // A taller sibling makes the three vertical positions visible. Actual ribbon
    // callbacks must move text/caret, retaining borders, selection and one Undo.
    document_->edit("Tall alignment sibling",[&](Edit& edit) {
        const auto p=find_story(edit.state(),table.cells[1]).blocks.front().id;
        edit.insert({p,find_paragraph(edit.state(),p).text.size()},"\nTall1\nTall2\nTall3");
    }); wait();
    active_->select_cells(id,table.cells[0],table.cells[0]);
    const auto fixed_cells=active_->layout()->pages[0].cells;
    double previous_y=-1;
    for(auto command:{cell_middle,cell_bottom}) {
        for(auto& [button,action]:command_buttons_) if(action==command) button->do_callback(); wait();
        const auto expected=command==cell_middle ? CellVerticalAlignment::center : CellVerticalAlignment::bottom;
        require(active_->editor().cell_vertical_alignment()==expected && active_->layout()->pages[0].cells==fixed_cells,"Ribbon alignment missed scope or changed borders");
        const auto& lines=active_->layout()->pages[0].lines;
        const auto line=std::find_if(lines.begin(),lines.end(),[&](const auto& item) { return item.story==table.cells[0]; });
        require(line!=lines.end() && line->top>previous_y,"Native vertical alignment did not move text downward"); previous_y=line->top;
    }
    active_->editable(false); const auto readonly_align=document_->snapshot(); bool alignment_rejected=false;
    try { active_->align_cells_vertically(CellVerticalAlignment::top); } catch(const std::logic_error&) { alignment_rejected=true; }
    require(alignment_rejected && document_->snapshot()==readonly_align,"Readonly vertical alignment changed content"); active_->editable(true);
#ifdef TYPELIOR_TEST_CAPTURE
    if(capture) {
        auto* saved_page=ribbon_->selected(); ribbon_->select(*table_page_); Fl::check(); window_.redraw(); Fl::flush();
        std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
        require(image && !fl_write_png((std::string(capture)+".cell-alignment-bottom.png").c_str(),image.get()),"Cannot capture aligned cells"); ribbon_->select(*saved_page);
    }
#endif
    for(auto& [button,command]:command_buttons_) if(command==cell_top) button->do_callback(); wait();
    require(active_->editor().cell_vertical_alignment()==CellVerticalAlignment::top,"Top alignment command failed");
    for(int undo_count=0;undo_count<4;++undo_count) document_->undo(); wait();
    require(find_table(*document_->snapshot(),id).cells==table.cells,"Alignment campaign Undo lost table owners");
    // A numeric exact row set through the reusable writer command keeps logical
    // text intact, and readonly guards reject before any publication.
    active_->select_cells(id,table.cells[0],table.cells[0]);
    active_->set_row_height({RowHeightRule::exact,720}); wait();
    require(active_->layout()->pages[0].cells[0].height==720,"Native exact row geometry missed command");
    const auto clipped_paragraph=find_story(*document_->snapshot(),table.cells[0]).blocks.front().id;
    document_->edit("Clipped caret fixture",[&](Edit& edit) { edit.insert({clipped_paragraph,0},"A\nB\nC\nD\nE\n"); }); wait();
    const auto last=find_paragraph(*document_->snapshot(),clipped_paragraph).text.size();
    active_->clear_table_selection(); active_->select({{{clipped_paragraph,last}},{{clipped_paragraph,last}}});
    bool clipped_context=false;
    active_->table_context_menu([&](auto&,const auto& context) { clipped_context=context.cell==table.cells[0]; });
    const auto saved_key=Fl::e_keysym; Fl::e_keysym=FL_Menu; canvas->handle(FL_KEYDOWN); Fl::e_keysym=saved_key;
    require(clipped_context,"Keyboard context for hidden caret escaped its exact row"); configure_table_context(*active_);
    document_->undo(); wait();
    active_->editable(false); const auto readonly_row=document_->snapshot(); bool row_rejected=false;
    try { active_->set_row_height({}); } catch(const std::logic_error&) { row_rejected=true; }
    require(row_rejected && document_->snapshot()==readonly_row,"Readonly row height changed content"); active_->editable(true);
    document_->undo(); wait();
    // Ribbon entry opens the actual Row page; Cancel remains a no-op.
    struct HeightDialog {
        bool seen=false,accept=false,apply=false,mixed=false;
        static void cancel(void* data) {
            auto& probe=*static_cast<HeightDialog*>(data); auto* modal=Fl::modal(); require(modal,"Row height modal missing");
            for(int i=0;i<modal->children();++i) if(auto* tabs=dynamic_cast<Fl_Tabs*>(modal->child(i))) probe.seen=std::string_view(tabs->value()->label())=="Row";
            auto* rule=dynamic_cast<Fl_Choice*>(control(*modal,"Row height"));
            auto* height=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Height (cm)"));
            auto* split=dynamic_cast<Fl_Tristate_Check_Button*>(control(*modal,"Allow row to split across pages"));
            require(rule && height && split,"Row draft controls missing");
            if(!probe.mixed) {
                auto* row=dynamic_cast<Fl_Choice*>(control(*modal,"Row"));
                auto* next=control(*modal,"Next"); auto* previous=control(*modal,"Previous");
                require(row && next && previous,"Row navigation missing");
                const auto before=row->value();
                if(next->active_r()) { next->do_callback(); require(row->value()==before+1,"Next row did not navigate"); previous->do_callback(); require(row->value()==before,"Previous row did not restore index"); }
            }
            if(probe.mixed) require(rule->value()==3 && !height->value() && split->state()==Fl_Tristate_Check_Button::State::mixed,"Mixed row selection was displayed as one source row");
            if(probe.mixed && !probe.apply) {
                auto* scope=dynamic_cast<Fl_Check_Button*>(control(*modal,"Apply to selected rows")); require(scope,"Mixed row scope missing");
                scope->value(0); scope->do_callback(); scope->value(1); scope->do_callback();
                require(rule->value()==3 && !height->value(),"Changing scope homogenized a mixed row draft");
                rule->value(1); rule->do_callback(); height->value(2); height->do_callback();
                rule->value(3); rule->do_callback();
                split->state(Fl_Tristate_Check_Button::State::on); split->do_callback();
                split->state(Fl_Tristate_Check_Button::State::mixed); split->do_callback();
            }
            if(probe.apply) {
                auto* scope=dynamic_cast<Fl_Check_Button*>(control(*modal,"Apply to selected rows")); require(scope,"Selected-row scope missing");
                scope->value(1); scope->do_callback();
                // Scope alone preserves each row. An explicit value authors both.
                rule->value(1); rule->do_callback(); height->value(1.27); height->do_callback();
                split->state(Fl_Tristate_Check_Button::State::on); split->do_callback();
            }
            auto* close=control(*modal,probe.accept ? "OK" : "Cancel"); require(close,"Row dialog decision missing"); close->do_callback();
        }
    } height_probe;
    const auto before_dialog=document_->snapshot(); Fl::add_timeout(.02,HeightDialog::cancel,&height_probe);
    for(auto& [button,command]:command_buttons_) if(command==row_height_settings) button->do_callback();
    Fl::remove_timeout(HeightDialog::cancel,&height_probe);
    require(height_probe.seen && document_->snapshot()==before_dialog,"Row ribbon page or Cancel failed");
    ribbon_->select(*table_design_page_);
    height_probe.seen=false; Fl::add_timeout(.02,HeightDialog::cancel,&height_probe);
    for(auto& [button,command]:command_buttons_) if(command==header_rows_settings) button->do_callback();
    Fl::remove_timeout(HeightDialog::cancel,&height_probe);
    require(height_probe.seen && document_->snapshot()==before_dialog,"Header ribbon page or Cancel failed");
    ribbon_->select(*table_page_);
    document_->edit("Mixed row draft fixture",[&](Edit& edit) {
        edit.set_table_row_height(id,0,{RowHeightRule::minimum,720}); edit.set_table_row_height(id,1,{RowHeightRule::exact,900,true});
    }); wait(); active_->select_cells(id,table.cells[0],table.cells[2]);
    const auto mixed=document_->snapshot(); height_probe.accept=true; height_probe.mixed=true;
    Fl::add_timeout(.02,HeightDialog::cancel,&height_probe); execute(row_height_settings); Fl::remove_timeout(HeightDialog::cancel,&height_probe);
    require(document_->snapshot()==mixed,"Plain Row OK homogenized mixed values");
    height_probe.apply=true; Fl::add_timeout(.02,HeightDialog::cancel,&height_probe); execute(row_height_settings); Fl::remove_timeout(HeightDialog::cancel,&height_probe); wait();
    require(active_->editor().row_height()==TableRowHeight{RowHeightRule::minimum,720,true},"Explicit mixed row height/split edit did not apply to selection");
    document_->undo(); document_->undo(); wait();
    require(find_table(*document_->snapshot(),id).row_heights.empty(),"Row draft campaign Undo retained metadata");
    // Actual host modeless toolbar commands retain the same structural target.
    execute(select_table_all);active_->scroll_to(0,0);wait();const auto toolbar_state=document_->snapshot();
    const auto first_cell=active_->layout()->pages[0].cells.front();const auto paper=active_->page_rectangle(0);
    const auto hx=paper.x+first_cell.left*active_->zoom()/15.-11,hy=paper.y+first_cell.top*active_->zoom()/15.-11;
    const int old_x=Fl::e_x,old_y=Fl::e_y,old_key=Fl::e_keysym,old_state=Fl::e_state;
    Fl::e_x=static_cast<int>(std::round(hx));Fl::e_y=static_cast<int>(std::round(hy));Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;Fl::e_state=0;
    auto* toolbar_canvas=active_->child(0);toolbar_canvas->handle(FL_MOVE);toolbar_canvas->handle(FL_PUSH);toolbar_canvas->handle(FL_RELEASE);
    Fl::e_x=old_x;Fl::e_y=old_y;Fl::e_keysym=old_key;Fl::e_state=old_state;
    require(table_toolbar_ && table_toolbar_->shown() && !Fl::modal() && !Fl::grab(),"Corner click did not show a modeless host toolbar");
    require(document_->snapshot()==toolbar_state && table_toolbar_target(),"Toolbar opening edited source or lost selection");
    if(capture && *capture) {
        table_toolbar_->redraw();Fl::check();Fl::flush();std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(table_toolbar_.get(),0,0,table_toolbar_->w(),table_toolbar_->h()));
        require(image && !fl_write_png((std::string(capture)+".table-toolbar.png").c_str(),image.get()),"Cannot capture table toolbar");
    }
    Fl_Widget* bold_action=nullptr;for(const auto& [widget,command]:table_toolbar_commands_) if(command==bold) bold_action=widget;
    require(bold_action,"Modeless toolbar bold command missing");bold_action->do_callback();wait();
    require(!table_toolbar_->shown() && document_->snapshot()!=toolbar_state && active_->table_selection()->kind==TableSelectionKind::table,"Toolbar command did not apply to the selected table");
    document_->undo();wait();
    // Undo restores values under a new revision; following checks use that exact picture.
    active_->select(old); execute(select_table_all);
    // Both contextual pages operate on the same table. Style controls author one
    // property edit and restore their native values after Undo.
    require(ribbon_->available(*table_design_page_),"Table design context is unavailable in a cell");
    ribbon_->select(*table_design_page_);
    const auto original_style=find_table(*document_->snapshot(),id).properties.style;
    for(int style=1;style<=4;++style) {
        table_style_choice_->value(style); table_style_choice_->do_callback(); wait();
        require(find_table(*document_->snapshot(),id).properties.style==static_cast<TableStyle>(style),"Ribbon table preset did not reach canonical properties");
        document_->undo(); wait(); require(find_table(*document_->snapshot(),id).properties.style==original_style,"Ribbon table preset did not undo once");
    }
    const auto flags_before=find_table(*document_->snapshot(),id).properties;
    for(auto command:{table_style_header,table_style_total,table_style_first,table_style_last,table_style_rows,table_style_columns}) {
        for(auto [button,action]:command_buttons_) if(action==command) button->do_callback(); wait();
        require(find_table(*document_->snapshot(),id).properties!=flags_before,"Ribbon table flag did not change properties");
        document_->undo(); wait(); require(find_table(*document_->snapshot(),id).properties==flags_before,"Ribbon table flag did not undo once");
    }
#ifdef TYPELIOR_TEST_CAPTURE
    if(capture) { window_.redraw(); Fl::check(); Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h())); require(image && !fl_write_png((std::string(capture)+".table-design.png").c_str(),image.get()),"Cannot capture table design ribbon"); }
#endif
    active_->editable(false); const auto readonly_style=document_->snapshot(); execute(table_style_header); execute(table_style_set); require(document_->snapshot()==readonly_style,"Readonly table design edited properties"); active_->editable(true);
    ribbon_->select(*table_page_);
    // Draft controls use production callbacks and canonical preview, with no
    // published edits until accepted. Palette state never touches OS clipboard.
    struct Appearance {
        Application* app; Snapshot before; bool accept; const char* capture;
        static void choose(void* data) {
            auto& probe=*static_cast<Appearance*>(data); auto* modal=Fl::modal(); require(modal,"Appearance modal missing");
            auto choose=[&](const char* label,int value) {
                auto* field=dynamic_cast<Fl_Choice*>(control(*modal,label)); require(field,"Appearance choice missing"); field->value(value); field->do_callback();
            };
            choose("Apply to",1); choose("Line style",5);
            auto* width=dynamic_cast<fltk_utils::OptionalNumber*>(control(*modal,"Border width (pt)")); require(width,"Border width missing"); width->value(1); width->do_callback();
            for(const auto& item:std::array<std::pair<const char*,std::uint32_t>,3>{{{"Border color",0x336699},{"Cell fill",0xffeecc},{"Pattern color",0x6699aa}}}) {
                auto* field=dynamic_cast<fltk_colorchooser::Button*>(control(*modal,item.first)); require(field,"Appearance palette missing"); field->selected_color(item.second); field->do_callback();
            }
            choose("Pattern",8); choose("Style",2);
            require(probe.app->document_->snapshot()==probe.before,"Appearance draft published before OK");
#ifdef TYPELIOR_TEST_CAPTURE
            if(probe.capture) for(int i=0;i<modal->children();++i) if(auto* tabs=dynamic_cast<Fl_Tabs*>(modal->child(i)))
                for(int page=0;page<tabs->children();++page) {
                    tabs->value(tabs->child(page)); modal->redraw(); Fl::check(); Fl::flush();
                    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                    require(image && !fl_write_png((std::string(probe.capture)+".table-appearance-"+std::to_string(page)+".png").c_str(),image.get()),"Cannot capture table appearance");
                }
#endif
            auto* finish=control(*modal,probe.accept ? "OK" : "Cancel"); require(finish,"Appearance decision missing"); finish->do_callback();
        }
    } appearance{this,document_->snapshot(),true,capture};
    Fl::add_timeout(.02,Appearance::choose,&appearance); execute(table_appearance); Fl::remove_timeout(Appearance::choose,&appearance); wait();
    const auto styled=document_->snapshot(); const auto& painted=find_table(*styled,id);
    require(painted.borders.size()==8 && painted.properties.style==TableStyle::blue && painted.properties.header_row && painted.properties.banded_rows,"Appearance OK lost preset or edge scope");
    for(auto owner:painted.cells) require(find_story(*styled,owner).shading==CellShading{0xffeecc,0x6699aa,ShadingPattern::percent_25},"Appearance OK lost selected-cell shading");
    document_->undo(); wait(); require(find_table(*document_->snapshot(),id).borders.empty(),"Appearance did not undo atomically");
    appearance.before=document_->snapshot(); appearance.accept=false; appearance.capture=nullptr;
    Fl::add_timeout(.02,Appearance::choose,&appearance); execute(table_appearance); Fl::remove_timeout(Appearance::choose,&appearance);
    require(document_->snapshot()==appearance.before,"Appearance Cancel authored changes");
    active_->editable(false); execute(table_appearance); execute(automatic_columns); execute(fixed_columns);
    require(document_->snapshot()==appearance.before && !Fl::modal(),"Readonly table appearance/width command changed content or opened modal"); active_->editable(true);
    active_->select_cells(id,table.cells[0],table.cells[0]);
    struct DirectionDraft {
        Application* app; Snapshot before; bool accept; const char* capture; int direction=2;
        static void choose(void* data) {
            auto& probe=*static_cast<DirectionDraft*>(data); auto* modal=Fl::modal(); require(modal,"Cell direction modal missing");
            auto* field=dynamic_cast<Fl_Choice*>(control(*modal,"Text direction")); require(field,"Cell direction choice missing"); field->value(probe.direction);
            require(probe.app->document_->snapshot()==probe.before,"Direction draft authored before acceptance");
#ifdef TYPELIOR_TEST_CAPTURE
            if(probe.capture) {
                modal->redraw(); Fl::check(); Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                require(image && !fl_write_png((std::string(probe.capture)+".cell-direction.png").c_str(),image.get()),"Cannot capture cell direction");
            }
#endif
            auto* close=control(*modal,probe.accept ? "OK" : "Cancel"); require(close,"Direction decision missing"); close->do_callback();
        }
    } direction_probe{this,document_->snapshot(),true,capture};
    Fl::add_timeout(.02,DirectionDraft::choose,&direction_probe); execute(cell_properties); Fl::remove_timeout(DirectionDraft::choose,&direction_probe); wait();
    require(find_story(*document_->snapshot(),table.cells[0]).text_direction==CellTextDirection::clockwise,"Cell direction OK lost value");
    const auto paragraph=find_story(*document_->snapshot(),table.cells[0]).blocks.front().id;
    active_->select({{{paragraph,0}},{{paragraph,0}}}); active_->focus_editor();
    typelior_test::NativeEvents::key(*canvas,FL_Down);
    require(active_->selection().last.position.byte_offset==1,"Down arrow did not advance clockwise cell text");
#ifdef TYPELIOR_TEST_CAPTURE
    if(capture) {
        window_.redraw(); Fl::check(); Fl::flush(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
        require(image && !fl_write_png((std::string(capture)+".cell-direction-document.png").c_str(),image.get()),"Cannot capture native rotated cell text");
    }
#endif
    auto cross_line=[&](int key) {
        document_->edit("Direction multiline fixture",[&](Edit& edit) { edit.insert({paragraph,0},"First\n"); }); wait();
        active_->select({{{paragraph,0}},{{paragraph,0}}}); active_->focus_editor();
        const auto source_before=document_->snapshot();
        // Arrows move to the next visible column, which can precede the next
        // authored LF when a compact automatic row wraps the word itself.
        const auto current_geometry=active_->layout(); require(bool(current_geometry),"Rotated navigation has no current geometry");
        std::vector<std::pair<std::size_t,std::size_t>> columns;
        for(const auto& page:current_geometry->pages) for(const auto& line:page.lines)
            if(line.paragraph==paragraph) columns.emplace_back(line.first,line.last);
        require(columns.size()>1,"Rotated navigation fixture has no second visible column");
        const auto [next_first,next_last]=columns[1];
        typelior_test::NativeEvents::key(*canvas,key);
        require(document_->snapshot()==source_before,"Across-axis navigation authored source text");
        if(active_->selection().last.position.paragraph!=paragraph || (active_->selection().last.position.byte_offset<next_first || active_->selection().last.position.byte_offset>next_last)) {
            std::cerr<<"Rotated cross-line key="<<key<<" state="<<Fl::e_state<<" goal source="<<paragraph<<" actual="<<active_->selection().last.position.byte_offset<<"\n";
            const auto geometry=active_->layout();
            if(!geometry) std::cerr<<"No current geometry; source revision="<<document_->snapshot()->revision<<'\n';
            else for(const auto& page:geometry->pages) for(const auto& line:page.lines) if(line.paragraph==paragraph) {
                const auto bounds=line_bounds(line); const auto visible=visible_vertical_bounds(line);
                std::cerr<<"line "<<line.first<<":"<<line.last<<" rotation="<<int(line.rotation.direction)<<" rect="<<bounds.x<<","<<bounds.y<<","<<bounds.width<<","<<bounds.height<<" clip="<<visible.top<<","<<visible.bottom<<"\n";
            }
        }
        require(active_->selection().last.position.paragraph==paragraph && active_->selection().last.position.byte_offset>=next_first && active_->selection().last.position.byte_offset<=next_last,"Across-axis arrow missed the next rotated line");
        document_->undo(); wait();
    };
    cross_line(FL_Left);
    document_->undo(); wait(); require(find_story(*document_->snapshot(),table.cells[0]).text_direction==CellTextDirection::horizontal,"Cell direction did not Undo atomically");
    active_->select_cells(id,table.cells[0],table.cells[0]); direction_probe.before=document_->snapshot(); direction_probe.direction=3; direction_probe.capture=nullptr;
    Fl::add_timeout(.02,DirectionDraft::choose,&direction_probe); execute(cell_properties); Fl::remove_timeout(DirectionDraft::choose,&direction_probe); wait();
    require(find_story(*document_->snapshot(),table.cells[0]).text_direction==CellTextDirection::counterclockwise,"Counterclockwise direction OK lost value");
    active_->select({{{paragraph,0}},{{paragraph,0}}}); active_->focus_editor();
    typelior_test::NativeEvents::key(*canvas,FL_Up);
    require(active_->selection().last.position.byte_offset==1,"Up arrow did not advance counterclockwise text"); cross_line(FL_Right);
    document_->undo(); wait(); require(find_story(*document_->snapshot(),table.cells[0]).text_direction==CellTextDirection::horizontal,"Counterclockwise Undo lost original direction");
    active_->select_cells(id,table.cells[0],table.cells[0]); direction_probe.before=document_->snapshot(); direction_probe.accept=false;
    Fl::add_timeout(.02,DirectionDraft::choose,&direction_probe); execute(cell_properties); Fl::remove_timeout(DirectionDraft::choose,&direction_probe);
    require(document_->snapshot()==direction_probe.before,"Direction Cancel authored a value");
    active_->editable(false); execute(cell_properties);
    require(document_->snapshot()==direction_probe.before && !Fl::modal(),"Readonly direction opened a dialog or changed data"); active_->editable(true);
    // Real design-ribbon controls apply only the structural range and preserve
    // the selected owners. Pen configuration itself creates no history entry.
    const auto quick_before=document_->snapshot();const auto owners=find_table(*quick_before,id).cells;
    active_->select_cells(id,owners[0],owners[1],TableSelectionKind::rows);
    table_border_line_->value(2);table_border_weight_->value(3);table_border_color_->selected_color(0x224466);
    require(document_->snapshot()==quick_before,"Configuring the table pen authored state");
    table_borders_menu_->value(2);table_borders_menu_->menu()[2].do_callback(table_borders_menu_);wait();
    require(!find_table(*document_->snapshot(),id).borders.empty() && active_->table_selection()->kind==TableSelectionKind::rows,"Outside-border menu lost the selected row");
    for(const auto& border_edge:find_table(*document_->snapshot(),id).borders) require(border_edge.style.line==BorderLine::dashed && border_edge.style.width==20 && border_edge.style.color==0x224466,"Ribbon pen style/weight/color did not reach shared edges");
    document_->undo();wait();
    table_fill_color_->selected_color(0xead6a4);table_fill_color_->do_callback();wait();
    require(find_story(*document_->snapshot(),owners[0]).shading.background==0xead6a4 && find_story(*document_->snapshot(),owners[1]).shading.background==0xead6a4,"Ribbon shading did not cover the selected row");
    require(find_story(*document_->snapshot(),owners[2]).shading==find_story(*quick_before,owners[2]).shading,"Ribbon shading changed an unselected cell");
#ifdef TYPELIOR_TEST_CAPTURE
    if(capture) {
        active_->clear_table_selection();ribbon_->select(*table_design_page_);Fl::check();Fl::flush();
        std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
        require(image && !fl_write_png((std::string(capture)+".table-design-ribbon.png").c_str(),image.get()),"Cannot capture table design ribbon");
        active_->select_cells(id,owners[0],owners[1],TableSelectionKind::rows);
    }
#endif
    document_->undo();wait();
    table_borders_menu_->value(0);table_borders_menu_->menu()[0].do_callback(table_borders_menu_);wait();
    for(const auto& border_edge:find_table(*document_->snapshot(),id).borders) require(border_edge.style.line==BorderLine::none,"No-borders menu used the current pen instead of explicit removal");
    document_->undo();wait();active_->editable(false);const auto quick_readonly=document_->snapshot();
    execute(table_fill_set);execute(table_border_apply);require(document_->snapshot()==quick_readonly,"Read-only ribbon appearance authored state");active_->editable(true);
    active_->select(old);
    ribbon_->select(*previous_page);
#endif
}
