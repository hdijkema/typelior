// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "property_dialog.h"
#include "font_catalog.h"
#include "ribbon_icons.h"
#include <fltk_toolbar_svg.h>
#include <fltk_css.h>
#include <fltk_utils/optional_number.h>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Multiline_Input.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Menu_Button.H>
#include <turjan/layout.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
using namespace turjan;
namespace {
constexpr double cm=1440./2.54;
// Rendered widths seed a private draft; the empty authored vector retains auto.
bool properties(Table& draft,const std::vector<Twips>& measured,std::optional<TableCellRange> selected,const std::vector<StoryId>& targets,std::optional<CellVerticalAlignment>& vertical,typelior::Presentation& text,bool dark,const DocumentCheckpoint& checkpoint) {
    using namespace typelior::property_ui;
    Dialog form(540,455,"Table properties",text);
    auto* tabs=new Fl_Tabs(12,12,516,380);
    auto* table=new Fl_Group(14,36,512,354); table->copy_label(text.tr("Table").c_str());
    auto* automatic=new Fl_Check_Button(24,62,480,24); automatic->copy_label(text.tr("Automatic width").c_str()); automatic->value(draft.column_widths.empty());
    auto number=[&](int x,int y,const char* caption) {
        auto* field=new fltk_utils::OptionalNumber(x,y,120,24); field->copy_label(text.tr(caption).c_str()); field->copy_tooltip(text.tr(caption).c_str());
        field->range(0,10000); field->precision(2); field->step(.1); return field;
    };
    auto widths=draft.column_widths.empty() ? measured : draft.column_widths;
    auto* total=number(170,105,"Preferred width (cm)");
    auto* alignment=choice(170,155,190,"Alignment",text);
    for(auto label:{"Left","Center","Right"}) option(*alignment,text.tr(label));
    alignment->value(static_cast<int>(draft.properties.alignment));
    auto* indent=number(170,205,"Left indent (cm)"); indent->value(draft.properties.left_indent/cm);
    table->end();
    auto* columns=new Fl_Group(14,36,512,354); columns->copy_label(text.tr("Column").c_str());
    auto* column=choice(170,62,190,"Column",text);
    for(std::size_t c=0;c<draft.columns;++c) option(*column,std::to_string(c+1));
    column->value(static_cast<int>(selected ? selected->column : 0));
    auto* width=number(170,108,"Width (cm)");
    auto* all=new Fl_Check_Button(24,155,480,24); all->copy_label(text.tr("Apply to selected columns").c_str()); all->value(selected && selected->columns>1);
    if(!selected || selected->columns==1) all->hide();
    auto* distribute=new Fl_Button(24,205,230,28); distribute->copy_label(text.tr("Distribute columns").c_str());
    columns->end();
    auto* cells=new Fl_Group(14,36,512,354); cells->copy_label(text.tr("Cell").c_str());
    auto* heading=new Fl_Box(24,58,468,24); heading->copy_label(text.tr("Vertical alignment").c_str()); heading->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    fltk_toolbar::SvgButton* cell_buttons[3]{};
    std::function<void()> choose_vertical[3];
    const char* cell_labels[]{"Top","Middle","Bottom"};
    const char* cell_icons[]{typelior::icons::cell_align_top,typelior::icons::cell_align_middle,typelior::icons::cell_align_bottom};
    for(int i=0;i<3;++i) {
        auto* button=new Fl_Css_Widget<fltk_toolbar::SvgButton>(text.stylesheet(),32+i*148,94,128,64);
        button->copy_label(text.tr(cell_labels[i]).c_str()); button->copy_tooltip(text.tr(cell_labels[i]).c_str());
        button->type(FL_RADIO_BUTTON); button->align(FL_ALIGN_INSIDE|FL_ALIGN_IMAGE_OVER_TEXT); button->svg(typelior::icons::themed(cell_icons[i],dark),28);
        button->value(vertical==static_cast<CellVerticalAlignment>(i)); cell_buttons[i]=button;
        choose_vertical[i]=[&,i] { vertical=static_cast<CellVerticalAlignment>(i); for(int n=0;n<3;++n) cell_buttons[n]->value(n==i); };
        on_change(*button,choose_vertical[i]);
    }
    if(!vertical) { auto* note=new Fl_Box(24,180,468,40); note->copy_label(text.tr("Mixed alignment; choose a value to apply").c_str()); note->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP); }
    cells->end();
    auto* alt=new Fl_Group(14,36,512,354); alt->copy_label(text.tr("Alternative text").c_str());
    auto* title=input(24,83,468,"Title",text); title->align(FL_ALIGN_TOP_LEFT); title->value(draft.properties.title.c_str());
    auto* description=new Fl_Multiline_Input(24,145,468,170); description->copy_label(text.tr("Description").c_str()); description->align(FL_ALIGN_TOP_LEFT); description->value(draft.properties.description.c_str());
    alt->end(); tabs->end(); tabs->value(table);
    auto load=[&] {
        std::int64_t sum=0; for(auto v:widths) sum+=v;
        total->value(sum/cm); width->value(widths.at(static_cast<std::size_t>(column->value()))/cm);
        if(automatic->value()) { total->deactivate(); width->deactivate(); distribute->deactivate(); }
        else { total->activate(); width->activate(); distribute->activate(); }
        if(alignment->value()==0) indent->activate(); else indent->deactivate();
    };
    std::function<void()> width_change=[&] {
        const auto value=width->value(); if(!value) return;
        const auto v=std::llround(*value*cm); if(v<=216 || v>INT32_MAX) return;
        if(all->value() && selected) for(auto c=selected->column;c<selected->column+selected->columns;++c) widths[c]=static_cast<Twips>(v);
        else widths.at(static_cast<std::size_t>(column->value()))=static_cast<Twips>(v);
        std::int64_t sum=0; for(auto n:widths) sum+=n; total->value(sum/cm);
    };
    std::function<void()> column_change=[&] { all->value(0); load(); };
    std::function<void()> total_change=[&] {
        const auto value=total->value(); if(!value || *value<=0) return;
        double sum=0; for(auto n:widths) sum+=n;
        double cumulative=0; Twips previous=0;
        const auto target=std::llround(*value*cm);
        for(auto& n:widths) { cumulative+=n; const auto next=static_cast<Twips>(std::llround(target*cumulative/sum)); n=next-previous; previous=next; }
        width->value(widths.at(static_cast<std::size_t>(column->value()))/cm);
    };
    std::function<void()> equal=[&] {
        const auto begin=all->value() && selected ? selected->column : 0, count=all->value() && selected ? selected->columns : draft.columns;
        std::int64_t sum=0; for(auto c=begin;c<begin+count;++c) sum+=widths[c];
        for(auto c=begin;c<begin+count;++c) widths[c]=static_cast<Twips>(sum/count+(c-begin<sum%count ? 1 : 0)); load();
    };
    std::function<void()> refresh=load;
    on_change(*width,width_change); on_change(*total,total_change); on_change(*column,column_change);
    on_change(*automatic,refresh); on_change(*alignment,refresh); on_change(*distribute,equal);
    load(); form.show(text,dark);
    while(form.accepted()) try {
        auto candidate=draft; candidate.column_widths=automatic->value() ? std::vector<Twips>{} : widths;
        if(!automatic->value() && (!width->value() || !total->value() || *width->value()*cm<=216 || *total->value()*cm<217*draft.columns)) throw std::invalid_argument("Enter valid table dimensions");
        const auto value=indent->value(); if(!value) throw std::invalid_argument("Enter a valid table indent");
        candidate.properties.alignment=static_cast<TableAlignment>(alignment->value()); candidate.properties.left_indent=static_cast<Twips>(std::llround(*value*cm));
        candidate.properties.title=title->value(); candidate.properties.description=description->value();
        validate_table_widths(candidate); validate_table_properties(candidate.properties);
        Document validation(checkpoint);
        validation.edit("Table properties",[&](Edit& edit) {
            edit.set_table_column_widths(candidate.id,candidate.column_widths); edit.set_table_properties(candidate.id,candidate.properties);
            if(vertical) for(auto cell:targets) edit.set_cell_vertical_alignment(cell,*vertical);
        });
        (void)layout_document(validation.snapshot(),typelior::font_catalog().bindings());
        draft=std::move(candidate); return true;
    } catch(const std::exception& error) { form.error(error,text); }
    return false;
}
}
// Native menu composition stays with the host; embedding applications replace the
// entire callback. Both ribbon and context actions use Application::execute.
void Application::configure_table_context(fltk_writer::Fl_Paged_Writer_View& view) {
    view.table_context_menu([this](auto& source,const auto& context) {
        active_=&source; Fl_Widget_Tracker alive(&source);
        auto* parent=Fl_Group::current(); Fl_Group::current(nullptr);
        Fl_Menu_Button menu(0,0,1,1); menu.type(Fl_Menu_Button::POPUP3); menu.box(FL_NO_BOX); Fl_Group::current(parent);
        menu.color(FL_BACKGROUND_COLOR); menu.textcolor(FL_FOREGROUND_COLOR); menu.selection_color(FL_SELECTION_COLOR); menu.textsize(13);
        auto item=[&](const std::string& name,Command command,bool enabled=true,int flags=0) {
            const auto at=menu.add(name.c_str(),0,nullptr,nullptr,flags|(enabled ? 0 : FL_MENU_INACTIVE));
            const_cast<Fl_Menu_Item*>(menu.menu())[at].argument(command);
        };
        for(auto [name,command]:{std::pair{"Cut",cut}, {"Copy",copy},{"Paste",paste}}) item(presentation_.tr(name),command,command==copy || source.editable());
        for(auto [name,command]:{std::pair{"Cell",select_cell},{"Row",select_row},{"Column",select_column},{"Whole table",select_table_all}})
            item(presentation_.tr("Select")+"/"+presentation_.tr(name),command);
        for(auto [name,command]:{std::pair{"Insert above",row_above},{"Insert below",row_below},{"Insert left",column_left},{"Insert right",column_right}})
            item(presentation_.tr("Insert")+"/"+presentation_.tr(name),command,source.editable());
        std::size_t count=1;
        if(context.selection) {
            count=0; const auto& g=*context.selection;
            for(const auto& a:table_cell_extents(find_table(*context.state,context.table))) if(a.row>=g.row && a.row<g.row+g.rows && a.column>=g.column && a.column<g.column+g.columns) ++count;
        }
        for(auto [name,command]:{std::pair{"Delete row",row_remove},{"Delete column",column_remove},{"Delete table",table_remove},{"Clear cell contents",clear_cells},{"Merge cells",cells_merge},{"Split cells...",cells_split},{"Distribute columns",distribute_columns},{"Table properties...",table_properties}})
            item(presentation_.tr(name),command,source.editable() && (command!=cells_merge || count>1) && (command!=cells_split || count==1));
        const auto& table=find_table(*context.state,context.table);
        const auto row=context.selection ? context.selection->row : table_cell_address(table,context.cell).value().row;
        item(presentation_.tr("Split table"),table_split,source.editable() && table_split_allowed(table,row));
        item(presentation_.tr("Join next table"),tables_join,source.editable() && table_join_candidate(*context.state,context.table).has_value());
        const auto alignment=source.editor().cell_vertical_alignment();
        for(auto [name,command,value]:{std::tuple{"Top",cell_top,CellVerticalAlignment::top},{"Middle",cell_middle,CellVerticalAlignment::center},{"Bottom",cell_bottom,CellVerticalAlignment::bottom}})
            item(presentation_.tr("Cell alignment")+"/"+presentation_.tr(name),command,source.editable(),FL_MENU_RADIO|(alignment==value ? FL_MENU_VALUE : 0));
        presentation_.stylesheet().apply(menu);
        // FLTK converts event-window coordinates to screen coordinates itself.
        const auto* picked=menu.menu()->popup(context.x,context.y,nullptr,nullptr,&menu);
        if(!picked || alive.deleted() || document_->snapshot()!=context.state) return;
        const auto action=static_cast<Command>(picked->argument());
        if((action==copy || action==cut) && !source.table_selection() && source.selection().first.position.paragraph==source.selection().last.position.paragraph && source.selection().first.position.byte_offset==source.selection().last.position.byte_offset)
            source.select_table(TableSelectionKind::cells);
        execute(action);
    });
}
// Private modal draft, canonical preflight and revision-checked one-command OK.
void Application::table_properties_dialog() {
    try {
        if(!active_->editable()) return;
        const auto state=document_->snapshot(); const auto layout=active_->layout();
        if(!layout) return;
        const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
        if(cell.kind!=StoryKind::table_cell) throw std::invalid_argument("Place the caret inside a table");
        auto draft=find_table(*state,cell.owner); std::vector<Twips> measured(draft.columns,0);
        double extent=0; for(const auto& page:layout->pages) for(const auto& value:page.cells) if(value.table==draft.id && value.row==0) extent+=value.width;
        const auto resolved=table_column_widths(*state,draft.id,extent);
        for(std::size_t c=0;c<draft.columns;++c) measured[c]=static_cast<Twips>(std::llround(resolved[c]));
        auto targets=active_->editor().selected_cell_stories(); if(targets.empty()) targets.push_back(cell.id);
        auto vertical=active_->editor().cell_vertical_alignment();
        if(!properties(draft,measured,active_->table_selection(),targets,vertical,presentation_,dark_,document_->checkpoint())) return;
        auto apply=[&](Edit& edit) {
            edit.set_table_column_widths(draft.id,draft.column_widths); edit.set_table_properties(draft.id,draft.properties);
            if(vertical) for(auto target:targets) edit.set_cell_vertical_alignment(target,*vertical);
        };
        document_->edit(state->revision,"Table properties",apply); active_->focus_editor(); status();
    } catch(const std::exception& error) { report_error(error); }
}

// Existing native controls edit only requested dimensions; canonical preflight
// keeps invalid refinement private until one accepted revision-checked command.
void Application::split_cell_dialog() {
    try {
        using namespace typelior::property_ui;
        if(!active_->editable()) throw std::logic_error("Writer view is read-only");
        const auto checkpoint=document_->checkpoint();
        const auto& cell=find_story(*checkpoint.state,paragraph_story(*checkpoint.state,active_->selected_paragraph()));
        if(cell.kind!=StoryKind::table_cell) throw std::invalid_argument("Place the caret inside a table");
        if(const auto selection=active_->table_selection()) {
            const auto& table=find_table(*checkpoint.state,cell.owner); const auto a=table_cell_address(table,cell.id).value();
            if(selection->row!=a.row || selection->column!=a.column || selection->rows!=a.rows || selection->columns!=a.columns) throw std::invalid_argument("Select one cell to split");
        }
        Dialog form(350,180,"Split cells",presentation_);
        auto* rows=new fltk_utils::OptionalNumber(165,30,130,24); rows->copy_label(presentation_.tr("Rows").c_str()); rows->copy_tooltip(presentation_.tr("Rows").c_str()); rows->range(1,64); rows->precision(0); rows->step(1); rows->value(1);
        auto* columns=new fltk_utils::OptionalNumber(165,70,130,24); columns->copy_label(presentation_.tr("Columns").c_str()); columns->copy_tooltip(presentation_.tr("Columns").c_str()); columns->range(1,64); columns->precision(0); columns->step(1); columns->value(2);
        form.show(presentation_,dark_);
        while(form.accepted()) try {
            const auto r=rows->value(),c=columns->value();
            if(!r || !c || *r<1 || *r>64 || *c<1 || *c>64 || std::floor(*r)!=*r || std::floor(*c)!=*c) throw std::invalid_argument("Split dimensions must be 1 to 64");
            auto action=[&](Edit& edit) { edit.split_table_cell(cell.owner,cell.id,static_cast<std::size_t>(*r),static_cast<std::size_t>(*c)); };
            Document validation(checkpoint); validation.edit("Split cell",action); (void)layout_document(validation.snapshot(),typelior::font_catalog().bindings());
            document_->edit(checkpoint.state->revision,"Split cell",action); active_->focus_editor(); status(); return;
        } catch(const std::exception& error) { form.error(error,presentation_); }
    } catch(const std::exception& error) { report_error(error); }
}

#endif
