// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "property_dialog.h"
#include "font_catalog.h"
#include "table_cell_widths.h"
#include "ribbon_icons.h"
#include <fltk_toolbar_svg.h>
#include <fltk_menu_icons.h>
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
#include <array>
#include <numeric>
using namespace turjan;
namespace {
constexpr double cm=1440./2.54;
using MarginsDraft=std::array<std::optional<Twips>,4>;
using CellDraft=std::array<std::optional<bool>,3>;
// Preserve mixed sides unless explicitly supplied; never recurse into nested cells.
void apply_margins(Edit& edit,const std::vector<StoryId>& targets,const MarginsDraft& draft) {
    if(std::none_of(draft.begin(),draft.end(),[](const auto& v) { return v.has_value(); })) return;
    for(auto cell:targets) {
        auto options=find_story(edit.state(),cell).cell_options; options.inherit_margins=false; edit.set_cell_options(cell,options);
        auto value=find_story(edit.state(),cell).margins; Twips* sides[]{&value.top,&value.right,&value.bottom,&value.left};
        for(std::size_t n=0;n<4;++n) if(draft[n]) *sides[n]=*draft[n];
        edit.set_cell_margins(cell,value);
    }
}
// Apply only explicit mixed-state choices; each nested owner stays independent.
void apply_options(Edit& edit,const std::vector<StoryId>& targets,const CellDraft& draft) {
    for(auto cell:targets) {
        auto options=find_story(edit.state(),cell).cell_options;
        bool* values[]{&options.wrap_text,&options.fit_text,&options.inherit_margins};
        for(std::size_t n=0;n<3;++n) if(draft[n]) *values[n]=*draft[n];
        edit.set_cell_options(cell,options);
    }
}
// Standard modal controls edit only a private policy draft; Cancel preserves it.
bool cell_options_dialog(CellDraft& draft,typelior::Presentation& text,bool dark) {
    using namespace typelior::property_ui;
    Dialog form(430,230,"Cell options",text);
    const char* labels[]{"Wrap text","Fit text","Same margins as the whole table"};
    Check* fields[3]{};
    for(std::size_t n=0;n<3;++n) {
        fields[n]=boolean(24,28+static_cast<int>(n)*38,382,labels[n],draft[n],text);
        fields[n]->copy_tooltip(text.tr("Gray dash keeps each cell's existing option.").c_str());
    }
    auto* note=new Fl_Box(24,144,382,30); note->copy_label(text.tr("Gray dash keeps each cell's existing option.").c_str()); note->align(FL_ALIGN_INSIDE|FL_ALIGN_LEFT|FL_ALIGN_WRAP);
    form.show(text,dark);
    if(!form.accepted()) return false;
    for(std::size_t n=0;n<3;++n) draft[n]=optional(*fields[n]);
    return true;
}
// Table defaults remain private until the outer property transaction is accepted.
bool default_margins_dialog(CellMargins& draft,typelior::Presentation& text,bool dark) {
    using namespace typelior::property_ui;
    Dialog form(420,260,"Default cell margins",text);
    const char* labels[]{"Top (cm)","Right (cm)","Bottom (cm)","Left (cm)"};
    const Twips values[]{draft.top,draft.right,draft.bottom,draft.left}; fltk_utils::OptionalNumber* fields[4]{};
    for(std::size_t n=0;n<4;++n) {
        auto* field=new fltk_utils::OptionalNumber(180,26+static_cast<int>(n)*40,170,24);
        field->copy_label(text.tr(labels[n]).c_str()); field->copy_tooltip(text.tr(labels[n]).c_str());
        field->range(0,254); field->precision(3); field->step(.05); field->value(values[n]/cm); fields[n]=field;
    }
    form.show(text,dark);
    while(form.accepted()) try {
        CellMargins candidate; Twips* sides[]{&candidate.top,&candidate.right,&candidate.bottom,&candidate.left};
        for(std::size_t n=0;n<4;++n) { const auto v=fields[n]->value(); if(!v) throw std::invalid_argument("Enter valid default cell margins"); *sides[n]=static_cast<Twips>(std::llround(*v*cm)); }
        validate_cell_margins(candidate); draft=candidate; return true;
    } catch(const std::exception& error) { form.error(error,text); }
    return false;
}
// Rendered widths seed a private draft; the empty authored vector retains auto.
bool properties(Table& draft,const std::vector<Twips>& measured,std::optional<TableCellRange> selected,const std::vector<StoryId>& targets,std::optional<CellVerticalAlignment>& vertical,std::optional<CellTextDirection>& direction,MarginsDraft& margin_draft,CellDraft& cell_draft,typelior::Presentation& text,bool dark,const DocumentCheckpoint& checkpoint,int initial_page) {
    using namespace typelior::property_ui;
    Dialog form(540,455,"Table properties",text);
    auto* tabs=new Fl_Tabs(12,12,516,380);
    auto* table=new Fl_Group(14,36,512,354); table->copy_label(text.tr("Table").c_str());
    auto* automatic=new Fl_Check_Button(24,62,480,24); automatic->copy_label(text.tr("Automatic width").c_str()); automatic->value(draft.column_widths.empty());
    auto number=[&](int x,int y,const char* caption) {
        auto* field=new fltk_utils::OptionalNumber(x,y,120,24); field->copy_label(text.tr(caption).c_str()); field->copy_tooltip(text.tr(caption).c_str());
        field->range(0,10000); field->precision(2); field->step(.1); return field;
    };
    auto widths=draft.column_widths.empty() || draft.properties.relative_width ? measured : draft.column_widths;
    bool widths_changed=false;
    auto* total=number(170,105,"Preferred width (cm)");
    auto* units=choice(310,105,182,"",text); option(*units,text.tr("Centimetres")); option(*units,"%"); units->value(draft.properties.relative_width ? 1 : 0);
    auto* alignment=choice(170,155,190,"Alignment",text);
    for(auto label:{"Left","Center","Right"}) option(*alignment,text.tr(label));
    alignment->value(static_cast<int>(draft.properties.alignment));
    auto* indent=number(170,205,"Left indent (cm)"); indent->value(draft.properties.left_indent/cm);
    auto* wrapping=choice(170,245,190,"Text wrapping",text);
    option(*wrapping,text.tr("None"));option(*wrapping,text.tr("Around"));wrapping->value(draft.properties.placement ? 1 : 0);
    bool body_table=false;for(const auto& block:find_story(*checkpoint.state,body_story).blocks) body_table |= block==Block{BlockKind::table,draft.id};
    if(!body_table) wrapping->deactivate();
    auto* rtl=new Fl_Check_Button(24,280,480,24); rtl->copy_label(text.tr("Right-to-left table").c_str()); rtl->value(draft.properties.right_to_left);
    auto* keep=new Fl_Check_Button(24,310,480,24); keep->copy_label(text.tr("Keep table together if possible").c_str()); keep->value(draft.properties.keep_together);
    keep->copy_tooltip(text.tr("Move the whole table to the next page if it fits there. Larger tables may span pages.").c_str());
    auto* default_margins=new Fl_Button(24,344,230,28); default_margins->copy_label(text.tr("Default cell margins...").c_str());
    table->end();
    auto heights=draft.row_heights; heights.resize(draft.rows); const auto original_heights=heights;
    auto* rows=new Fl_Group(14,36,512,354); rows->copy_label(text.tr("Row").c_str());
    auto* row=choice(170,62,190,"Row",text);
    for(std::size_t r=0;r<draft.rows;++r) option(*row,std::to_string(r+1));
    row->value(static_cast<int>(selected ? selected->row : 0));
    auto* height_rule=choice(170,108,190,"Row height",text);
    for(auto label:{"Automatic","At least","Exactly","Keep existing"}) option(*height_rule,text.tr(label));
    auto* height=number(170,154,"Height (cm)"); height->precision(3); height->step(.05);
    auto* row_scope=new Fl_Check_Button(24,199,480,24); row_scope->copy_label(text.tr("Apply to selected rows").c_str()); row_scope->value(selected && selected->rows>1);
    if(!selected || selected->rows==1) row_scope->hide();
    auto* headers=number(170,245,"Header rows"); headers->range(0,static_cast<double>(draft.rows)); headers->precision(0); headers->step(1); headers->value(static_cast<double>(draft.header_rows));
    headers->copy_tooltip(text.tr("Repeat the first N rows on following pages. Zero disables repetition.").c_str());
    auto* split=boolean(24,281,480,"Allow row to split across pages",std::nullopt,text);
    split->copy_tooltip(text.tr("Continuation supports horizontal text and complete nested row groups, with vertical alignment per page fragment. Every row connected by merged cells must allow splitting; exact rows stay intact.").c_str());
    auto* height_note=new Fl_Box(24,314,468,68); height_note->copy_label(text.tr("Exact height retains and clips overflow. Header rows always start at the top of the table.").c_str()); height_note->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    auto* previous_row=new Fl_Button(370,62,60,24); previous_row->copy_label(text.tr("Previous").c_str());
    auto* next_row=new Fl_Button(436,62,60,24); next_row->copy_label(text.tr("Next").c_str());
    rows->end();
    auto* columns=new Fl_Group(14,36,512,354); columns->copy_label(text.tr("Column").c_str());
    auto* column=choice(170,62,190,"Column",text);
    for(std::size_t c=0;c<draft.columns;++c) option(*column,std::to_string(c+1));
    column->value(static_cast<int>(selected ? selected->column : 0));
    auto* width=number(170,108,"Width (cm)");
    auto* all=new Fl_Check_Button(24,155,480,24); all->copy_label(text.tr("Apply to selected columns").c_str()); all->value(selected && selected->columns>1);
    if(!selected || selected->columns==1) all->hide();
    auto* distribute=new Fl_Button(24,205,230,28); distribute->copy_label(text.tr("Distribute columns").c_str());
    auto* previous_column=new Fl_Button(370,62,60,24); previous_column->copy_label(text.tr("Previous").c_str());
    auto* next_column=new Fl_Button(436,62,60,24); next_column->copy_label(text.tr("Next").c_str());
    columns->end();
    auto* cells=new Fl_Group(14,36,512,354); cells->copy_label(text.tr("Cell").c_str());
    auto* cell_width=number(170,62,"Preferred cell width");
    cell_width->copy_tooltip(text.tr("A cell width adjusts its covered columns. Empty keeps existing widths.").c_str());
    auto* cell_units=choice(310,62,182,"",text); cell_units->copy_tooltip(text.tr("Cell width units").c_str()); option(*cell_units,text.tr("Centimetres")); option(*cell_units,"%"); cell_units->value(0);
    bool cell_width_changed=false,cell_was_automatic=false;
    auto* heading=new Fl_Box(24,99,468,24); heading->copy_label(text.tr("Vertical alignment").c_str()); heading->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    fltk_toolbar::SvgButton* cell_buttons[3]{};
    std::function<void()> choose_vertical[3];
    const char* cell_labels[]{"Top","Middle","Bottom"};
    const char* cell_icons[]{typelior::icons::cell_align_top,typelior::icons::cell_align_middle,typelior::icons::cell_align_bottom};
    for(int i=0;i<3;++i) {
        auto* button=new Fl_Css_Widget<fltk_toolbar::SvgButton>(text.stylesheet(),32+i*148,130,128,54);
        button->copy_label(text.tr(cell_labels[i]).c_str()); button->copy_tooltip(text.tr(cell_labels[i]).c_str());
        button->type(FL_RADIO_BUTTON); button->align(FL_ALIGN_INSIDE|FL_ALIGN_IMAGE_OVER_TEXT); button->svg(typelior::icons::themed(cell_icons[i],dark),28);
        button->value(vertical==static_cast<CellVerticalAlignment>(i)); cell_buttons[i]=button;
        choose_vertical[i]=[&,i] { vertical=static_cast<CellVerticalAlignment>(i); for(int n=0;n<3;++n) cell_buttons[n]->value(n==i); };
        on_change(*button,choose_vertical[i]);
    }
    if(!vertical) heading->copy_tooltip(text.tr("Mixed alignment; choose a value to apply").c_str());
    auto* text_direction=choice(170,213,320,"Text direction",text);
    for(auto label:{"Keep existing","Horizontal","Rotate 90 degrees","Rotate 270 degrees"}) option(*text_direction,text.tr(label));
    text_direction->value(direction ? static_cast<int>(*direction)+1 : 0);
    auto* margins_caption=new Fl_Box(24,247,148,22); margins_caption->copy_label(text.tr("Cell margins").c_str()); margins_caption->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    auto* inherit_margins=boolean(180,247,312,"Same margins as the whole table",cell_draft[2],text);
    inherit_margins->copy_tooltip(text.tr("Gray dash keeps each cell's existing option.").c_str());
    fltk_utils::OptionalNumber* margin_fields[4]{};
    const char* captions[]{"Top (cm)","Right (cm)","Bottom (cm)","Left (cm)"};
    for(std::size_t n=0;n<4;++n) {
        auto* field=number(n%2 ? 370 : 130,n<2 ? 278 : 318,captions[n]); field->range(0,254); field->precision(3); field->step(.05);
        field->value(margin_draft[n] ? std::optional<double>(*margin_draft[n]/cm) : std::nullopt); margin_fields[n]=field;
    }
    auto* mixed_note=new Fl_Box(24,354,352,26); mixed_note->copy_label(text.tr("Empty margins keep each cell's existing value.").c_str()); mixed_note->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    auto* options_button=new Fl_Button(398,354,94,26); options_button->copy_label(text.tr("Options...").c_str());
    cells->end();
    auto* alt=new Fl_Group(14,36,512,354); alt->copy_label(text.tr("Alternative text").c_str());
    auto* title=input(24,83,468,"Title",text); title->align(FL_ALIGN_TOP_LEFT); title->value(draft.properties.title.c_str());
    auto* description=new Fl_Multiline_Input(24,145,468,170); description->copy_label(text.tr("Description").c_str()); description->align(FL_ALIGN_TOP_LEFT); description->value(draft.properties.description.c_str());
    alt->end(); tabs->end(); tabs->value(initial_page==1 ? rows : initial_page==2 ? cells : table);
    std::array<std::function<void()>,4> margin_changes;
    MarginsDraft edited_margins{};
    for(std::size_t n=0;n<4;++n) {
        margin_changes[n]=[&,n] {
            const auto value=margin_fields[n]->value();edited_margins[n]=value ? std::optional<Twips>(static_cast<Twips>(std::llround(*value*cm))) : std::nullopt;
            if(value) {cell_draft[2]=false;inherit_margins->state(Check::State::off);}
        };
        on_change(*margin_fields[n],margin_changes[n]);
    }
    auto load_margins=[&] {
        MarginsDraft common{}; bool first=true;
        for(auto target:targets) {
            const auto& original=find_story(*checkpoint.state,target);
            const bool inherit=cell_draft[2].value_or(original.cell_options.inherit_margins);
            const auto m=inherit ? draft.properties.cell_margins : cell_margins(find_table(*checkpoint.state,draft.id),original);
            const Twips values[]{m.top,m.right,m.bottom,m.left};
            for(std::size_t n=0;n<4;++n) {
                const auto value=edited_margins[n].value_or(values[n]);
                if(first) common[n]=value; else if(common[n] && *common[n]!=value) common[n].reset();
            }
            first=false;
        }
        for(std::size_t n=0;n<4;++n) {
            auto* field=margin_fields[n];
            field->value(common[n] ? std::optional<double>(*common[n]/cm) : std::nullopt);
            if(cell_draft[2]==true) field->deactivate(); else field->activate();
            text.stylesheet().apply(*field);
        }
    };
    // Both entry points edit the same private inheritance flag. An explicit
    // opt-out enables the four fields immediately without a nested dialog.
    auto sync_inherit=[&] {
        inherit_margins->state(cell_draft[2] ? (*cell_draft[2] ? Check::State::on : Check::State::off) : Check::State::mixed);
        if(cell_draft[2]==true) edited_margins={};
        load_margins();
    };
    std::function<void()> inherit_change=[&] {cell_draft[2]=optional(*inherit_margins);sync_inherit();};
    std::function<void()> options_change=[&] { if(cell_options_dialog(cell_draft,text,dark)) sync_inherit(); };
    std::function<void()> defaults_change=[&] { if(default_margins_dialog(draft.properties.cell_margins,text,dark)) load_margins(); };
    on_change(*inherit_margins,inherit_change);on_change(*options_button,options_change); on_change(*default_margins,defaults_change);
    load_margins();
    auto load_cell_width=[&] {
        std::optional<Twips> common;
        bool first=true;
        for(auto target:targets) {
            const auto a=table_cell_address(draft,target).value(); Twips sum=0;
            for(auto c=a.column;c<a.column+a.columns;++c) sum+=widths[c];
            if(first) { common=sum; first=false; } else if(common && *common!=sum) common.reset();
        }
        const auto total_width=std::accumulate(widths.begin(),widths.end(),std::int64_t{0});
        cell_width->range(0,cell_units->value() ? 100 : 10000);
        cell_width->value(common ? std::optional<double>(cell_units->value() ? *common*100./total_width : *common/cm) : std::nullopt);
    };
    auto load=[&] {
        std::int64_t sum=0; for(auto v:widths) sum+=v;
        total->copy_label(text.tr(units->value() ? "Preferred width (%)" : "Preferred width (cm)").c_str());
        total->range(0,units->value() ? 100 : 10000);
        total->value(units->value() ? (draft.properties.relative_width ? draft.properties.relative_width/100. : 100.) : sum/cm); width->value(widths.at(static_cast<std::size_t>(column->value()))/cm);
        if(automatic->value()) { total->deactivate(); width->deactivate(); distribute->deactivate(); units->deactivate(); }
        else { total->activate(); width->activate(); distribute->activate(); units->activate(); }
        previous_column->activate(); next_column->activate();
        if(column->value()==0) previous_column->deactivate();
        if(column->value()+1==static_cast<int>(draft.columns)) next_column->deactivate();
        if(!cell_width_changed) load_cell_width();
        if(alignment->value()==0) indent->activate(); else indent->deactivate();
        for(auto* field:{total,width,indent}) text.stylesheet().apply(*field);
    };
    auto load_height=[&] {
        const auto begin=row_scope->value() && selected ? selected->row : static_cast<std::size_t>(row->value());
        const auto count=row_scope->value() && selected ? selected->rows : 1;
        const auto value=heights.at(begin);
        std::optional<RowHeightRule> rule=value.rule; std::optional<Twips> size=value.value;
        std::optional<bool> permission=value.allow_split;
        for(auto r=begin+1;r<begin+count;++r) {
            if(rule && heights[r].rule!=*rule) rule.reset();
            if(size && heights[r].value!=*size) size.reset();
            if(permission && heights[r].allow_split!=*permission) permission.reset();
        }
        height_rule->value(rule ? static_cast<int>(*rule) : 3);
        height->value(rule && size ? std::optional<double>(*size/cm) : std::nullopt);
        split->state(permission ? (*permission ? Check::State::on : Check::State::off) : Check::State::mixed);
        split->copy_tooltip(text.tr("Gray dash keeps each row's existing split permission.").c_str());
        if(!rule || *rule==RowHeightRule::automatic) height->deactivate(); else height->activate();
        previous_row->activate(); next_row->activate();
        if(row->value()==0) previous_row->deactivate();
        if(row->value()+1==static_cast<int>(draft.rows)) next_row->deactivate();
        text.stylesheet().apply(*height);
    };
    std::function<void()> change_height=[&] {
        const auto begin=row_scope->value() && selected ? selected->row : static_cast<std::size_t>(row->value());
        const auto count=row_scope->value() && selected ? selected->rows : 1;
        const auto value=height->value();
        if(height_rule->value()==3 || (height_rule->value()!=0 && !value)) {
            for(auto r=begin;r<begin+count;++r) { heights[r].rule=original_heights[r].rule; heights[r].value=original_heights[r].value; }
            return;
        }
        const auto rule=static_cast<RowHeightRule>(height_rule->value());
        if(rule!=RowHeightRule::automatic && (*value<=0 || *value*cm>INT32_MAX)) return;
        const auto size=rule==RowHeightRule::automatic ? 0 : static_cast<Twips>(std::llround(*value*cm));
        for(auto r=begin;r<begin+count;++r) { heights[r].rule=rule; heights[r].value=size; }
    };
    std::function<void()> change_rule=[&] {
        if(height_rule->value()==0 || height_rule->value()==3) height->deactivate();
        else { height->activate(); if(!height->value() || *height->value()<=0) height->value(.5); }
        text.stylesheet().apply(*height); change_height();
    };
    std::function<void()> change_row=[&] { row_scope->value(0); load_height(); };
    std::function<void()> change_scope=load_height;
    std::function<void()> prev_row=[&] { if(row->value()>0) { row->value(row->value()-1); change_row(); } };
    std::function<void()> following_row=[&] { if(row->value()+1<static_cast<int>(draft.rows)) { row->value(row->value()+1); change_row(); } };
    on_change(*height,change_height); on_change(*height_rule,change_rule); on_change(*row,change_row); on_change(*row_scope,change_scope);
    on_change(*previous_row,prev_row); on_change(*next_row,following_row);
    std::function<void()> change_split=[&] {
        const auto value=optional(*split);
        const auto begin=row_scope->value() && selected ? selected->row : static_cast<std::size_t>(row->value());
        const auto count=row_scope->value() && selected ? selected->rows : 1;
        for(auto r=begin;r<begin+count;++r) heights[r].allow_split=value.value_or(original_heights[r].allow_split);
    };
    on_change(*split,change_split);
    load_height();
    std::function<void()> width_change=[&] {
        const auto value=width->value(); if(!value) return;
        const auto v=std::llround(*value*cm); if(v<=0 || v>INT32_MAX) return;
        widths_changed=true; cell_width_changed=false;
        // A numeric centimetre column edit chooses physical width explicitly.
        units->value(0); draft.properties.relative_width=0;
        total->copy_label(text.tr("Preferred width (cm)").c_str()); total->range(0,10000);
        if(all->value() && selected) for(auto c=selected->column;c<selected->column+selected->columns;++c) widths[c]=static_cast<Twips>(v);
        else widths.at(static_cast<std::size_t>(column->value()))=static_cast<Twips>(v);
        std::int64_t sum=0; for(auto n:widths) sum+=n; if(!units->value()) total->value(sum/cm);
        load_cell_width();
    };
    std::function<void()> column_change=[&] { all->value(0); load(); };
    std::function<void()> prev_column=[&] { if(column->value()>0) { column->value(column->value()-1); column_change(); } };
    std::function<void()> following_column=[&] { if(column->value()+1<static_cast<int>(draft.columns)) { column->value(column->value()+1); column_change(); } };
    on_change(*previous_column,prev_column); on_change(*next_column,following_column);
    std::function<void()> total_change=[&] {
        cell_width_changed=false;
        if(units->value()) { const auto value=total->value(); if(value && *value>0) draft.properties.relative_width=static_cast<Twips>(std::llround(*value*100)); return; }
        widths_changed=true;
        const auto value=total->value(); if(!value || *value<=0) return;
        double sum=0; for(auto n:widths) sum+=n;
        double cumulative=0; Twips previous=0;
        const auto target=std::llround(*value*cm);
        for(auto& n:widths) { cumulative+=n; const auto next=static_cast<Twips>(std::llround(target*cumulative/sum)); n=next-previous; previous=next; }
        width->value(widths.at(static_cast<std::size_t>(column->value()))/cm); load_cell_width();
    };
    std::function<void()> equal=[&] {
        widths_changed=true; cell_width_changed=false;
        const auto begin=all->value() && selected ? selected->column : 0, count=all->value() && selected ? selected->columns : draft.columns;
        std::int64_t sum=0; for(auto c=begin;c<begin+count;++c) sum+=widths[c];
        for(auto c=begin;c<begin+count;++c) widths[c]=static_cast<Twips>(sum/count+(c-begin<sum%count ? 1 : 0)); load();
    };
    std::function<void()> refresh=load;
    std::function<void()> cell_change=[&] {
        const bool pending=cell_width_changed; const auto entered=cell_width->value();
        cell_width_changed=entered.has_value();
        if(cell_width_changed) {
            if(!pending) cell_was_automatic=automatic->value()!=0;
            automatic->value(0);
        } else if(pending) automatic->value(cell_was_automatic);
        // Clearing the request restores the previous auto policy and leaves the
        // input empty, rather than authoring measured widths as a side effect.
        load(); cell_width->value(entered);
    };
    std::function<void()> cell_unit_change=[&] {
        if(cell_width_changed) {
            const auto sum=std::accumulate(widths.begin(),widths.end(),std::int64_t{0});
            const auto value=cell_width->value().value();
            cell_width->range(0,cell_units->value() ? 100 : 10000);
            cell_width->value(cell_units->value() ? value*cm*100/sum : value*sum/100/cm);
        } else load_cell_width();
    };
    on_change(*cell_width,cell_change); on_change(*cell_units,cell_unit_change);
    on_change(*width,width_change); on_change(*total,total_change); on_change(*column,column_change);
    std::function<void()> unit_change=[&] { cell_width_changed=false; if(units->value()) draft.properties.relative_width=10000; else { draft.properties.relative_width=0; widths_changed=true; } load(); text.stylesheet().apply(*total); };
    on_change(*units,unit_change);
    std::function<void()> automatic_change=[&] { cell_width_changed=false; load(); };
    on_change(*automatic,automatic_change); on_change(*alignment,refresh); on_change(*distribute,equal);
    load(); form.show(text,dark);
    while(form.accepted()) try {
        if((height_rule->value()==1 || height_rule->value()==2) && height->value() && (*height->value()<=0 || *height->value()*cm<.5)) throw std::invalid_argument("Enter a valid row height");
        direction=text_direction->value() ? std::optional<CellTextDirection>(static_cast<CellTextDirection>(text_direction->value()-1)) : std::nullopt;
        auto candidate=draft; candidate.row_heights=heights; validate_table_heights(candidate);
        const auto header_count=headers->value();
        if(!header_count || *header_count<0 || *header_count>draft.rows || std::floor(*header_count)!=*header_count) throw std::invalid_argument("Enter a valid header row count");
        candidate.header_rows=static_cast<std::size_t>(*header_count); validate_table_headers(candidate);
        candidate.column_widths=automatic->value() ? std::vector<Twips>{} : widths_changed || draft.column_widths.empty() ? widths : draft.column_widths;
        candidate.properties.relative_width=automatic->value() || !units->value() ? 0 : static_cast<Twips>(std::llround(total->value().value_or(0)*100));
        if(cell_width_changed && !automatic->value()) {
            const auto value=cell_width->value().value_or(0);
            const auto sum=std::accumulate(widths.begin(),widths.end(),std::int64_t{0});
            const auto requested=std::llround(cell_units->value() ? value*sum/100 : value*cm);
            if(requested<=0 || requested>INT32_MAX) throw std::invalid_argument("Enter a valid cell width");
            candidate.column_widths=typelior::cell_column_widths(draft,widths,targets,static_cast<Twips>(requested),cell_units->value()!=0);
            if(!cell_units->value()) candidate.properties.relative_width=0;
        }
        candidate.properties.right_to_left=rtl->value()!=0;
        candidate.properties.keep_together=keep->value()!=0;
        if(wrapping->value()) {if(!candidate.properties.placement) candidate.properties.placement=TablePlacement{};}
        else candidate.properties.placement.reset();
        margin_draft=edited_margins;
        if(!automatic->value() && (!width->value() || !total->value() || *width->value()<=0 || *total->value()<=0)) throw std::invalid_argument("Enter valid table dimensions");
        const auto value=indent->value(); if(!value) throw std::invalid_argument("Enter a valid table indent");
        candidate.properties.alignment=static_cast<TableAlignment>(alignment->value()); candidate.properties.left_indent=static_cast<Twips>(std::llround(*value*cm));
        candidate.properties.title=title->value(); candidate.properties.description=description->value();
        validate_table_widths(candidate); validate_table_properties(candidate.properties);
        Document validation(checkpoint);
        validation.edit("Table properties",[&](Edit& edit) {
            // Materialize opt-outs against the values visible when the dialog opened.
            apply_options(edit,targets,cell_draft);
            edit.set_table_column_widths(candidate.id,candidate.column_widths); edit.set_table_properties(candidate.id,candidate.properties);
            edit.set_table_header_rows(candidate.id,candidate.header_rows);
            for(std::size_t r=0;r<candidate.rows;++r) edit.set_table_row_height(candidate.id,r,candidate.row_heights[r]);
            if(vertical) for(auto cell:targets) edit.set_cell_vertical_alignment(cell,*vertical);
            if(direction) for(auto cell:targets) edit.set_cell_text_direction(cell,*direction);
            apply_margins(edit,targets,margin_draft);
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
    view.table_toolbar([this](auto& source,const auto& context) {show_table_toolbar(source,context);});
    configure_content_context(view);
    view.table_context_menu([this](auto& source,const auto& context) {
        active_=&source; Fl_Widget_Tracker alive(&source);
        auto* parent=Fl_Group::current(); Fl_Group::current(nullptr);
        Fl_Menu_Button menu(0,0,1,1); menu.type(Fl_Menu_Button::POPUP3); menu.box(FL_NO_BOX); Fl_Group::current(parent);
        menu.color(FL_BACKGROUND_COLOR); menu.textcolor(FL_FOREGROUND_COLOR); menu.selection_color(FL_SELECTION_COLOR); menu.textsize(13);
        std::vector<std::pair<Command,const char*>> artwork;
        auto item=[&](const std::string& name,Command command,bool enabled=true,int flags=0) {
            const int shortcut=command==copy ? FL_CTRL+'c' : command==cut ? FL_CTRL+'x' : command==paste ? FL_CTRL+'v' : 0;
            const auto at=menu.add(name.c_str(),shortcut,nullptr,nullptr,flags|(enabled ? 0 : FL_MENU_INACTIVE));
            const_cast<Fl_Menu_Item*>(menu.menu())[at].argument(command);
            const char* svg=nullptr;
            switch(command) {
            case cut: svg=typelior::icons::cut; break; case copy: svg=typelior::icons::copy; break; case paste: svg=typelior::icons::paste; break;
            case select_cell: case select_row: case select_column: case select_table_all: svg=typelior::icons::layout_select; break;
            case row_above: svg=typelior::icons::layout_insert_above; break; case row_below: svg=typelior::icons::layout_insert_below; break;
            case column_left: svg=typelior::icons::layout_insert_left; break; case column_right: svg=typelior::icons::layout_insert_right; break;
            case row_remove: case column_remove: case table_remove: svg=typelior::icons::layout_delete; break;
            case clear_cells: svg=typelior::icons::clear_format; break;
            case cells_merge: svg=typelior::icons::layout_merge; break; case cells_split: svg=typelior::icons::layout_split_cells; break;
            case table_split: svg=typelior::icons::layout_split_table; break; case tables_join: svg=typelior::icons::layout_join_tables; break;
            case distribute_columns: svg=typelior::icons::layout_distribute_columns; break; case distribute_rows: svg=typelior::icons::layout_distribute_rows; break;
            case fit_contents: case fit_window: case fixed_columns: svg=typelior::icons::layout_automatic_width; break;
            case row_height_settings: svg=typelior::icons::row_height; break; case header_rows_settings: svg=typelior::icons::repeat_header; break;
            case cell_properties: case table_properties: svg=typelior::icons::layout_properties; break;
            case table_appearance: svg=typelior::icons::table_appearance; break;
            case cell_top: svg=typelior::icons::cell_align_top; break; case cell_middle: svg=typelior::icons::cell_align_middle; break; case cell_bottom: svg=typelior::icons::cell_align_bottom; break;
            default: break;
            }
            if(svg) artwork.push_back({command,svg});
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
        for(auto [name,command]:{std::pair{"Delete row",row_remove},{"Delete column",column_remove},{"Delete table",table_remove},{"Clear cell contents",clear_cells},{"Merge cells",cells_merge},{"Split cells...",cells_split},{"Distribute columns",distribute_columns},{"Distribute rows",distribute_rows},{"Fit contents",fit_contents},{"Fit window",fit_window},{"Fixed columns",fixed_columns},{"Cell properties...",cell_properties},{"Borders and shading...",table_appearance},{"Row height...",row_height_settings},{"Header rows...",header_rows_settings},{"Table properties...",table_properties}})
        {
            const auto group=command==distribute_columns || command==distribute_rows || command==row_height_settings || command==header_rows_settings ? "Size" : command==fit_contents || command==fit_window || command==fixed_columns ? "AutoFit" : "";
            auto caption=presentation_.tr(name);
            if(command==row_remove) caption=presentation_.tr("Delete selected rows")+" ("+std::to_string(context.selection ? context.selection->rows : 1)+")";
            if(command==column_remove) caption=presentation_.tr("Delete selected columns")+" ("+std::to_string(context.selection ? context.selection->columns : 1)+")";
            if(command==table_remove) caption=presentation_.tr("Delete table and contents");
            if(command==clear_cells) caption=presentation_.tr("Clear selected cell contents")+" ("+std::to_string(count)+")";
            item((std::string_view(group).empty() ? std::string{} : presentation_.tr(group)+"/")+caption,command,source.editable() && (command!=cells_merge || count>1) && (command!=cells_split || count==1));
        }
        const auto& table=find_table(*context.state,context.table);
        const auto row=context.selection ? context.selection->row : table_cell_address(table,context.cell).value().row;
        item(presentation_.tr("Split table"),table_split,source.editable() && table_split_allowed(table,row));
        item(presentation_.tr("Join next table"),tables_join,source.editable() && table_join_candidate(*context.state,context.table).has_value());
        const auto alignment=source.editor().cell_vertical_alignment();
        for(auto [name,command,value]:{std::tuple{"Top",cell_top,CellVerticalAlignment::top},{"Middle",cell_middle,CellVerticalAlignment::center},{"Bottom",cell_bottom,CellVerticalAlignment::bottom}})
            item(presentation_.tr("Cell alignment")+"/"+presentation_.tr(name),command,source.editable(),FL_MENU_RADIO|(alignment==value ? FL_MENU_VALUE : 0));
        presentation_.stylesheet().apply(menu);
        // Attach after all native item construction and CSS label padding. The
        // scoped adapter restores captions before FLTK frees its owned strings.
        fltk_toolbar::MenuIcons images(menu,source.window()->screen_num());
        for(int index=0;index<menu.size();++index) {
            const auto& entry=menu.menu()[index]; if(!entry.label()) continue;
            if(entry.submenu()) {
                for(auto [caption,svg]:{std::pair{"Select",typelior::icons::layout_select},{"Insert",typelior::icons::layout_insert_above},{"Size",typelior::icons::row_height},{"AutoFit",typelior::icons::layout_automatic_width},{"Cell alignment",typelior::icons::cell_align_middle}})
                    if(presentation_.tr(caption)==entry.label()) { images.svg(index,typelior::icons::themed(svg,dark_)); break; }
                continue;
            }
            for(const auto& [command,svg]:artwork) if(entry.argument()==command) { images.svg(index,typelior::icons::themed(svg,dark_)); break; }
        }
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
void Application::table_properties_dialog(int initial_page) {
    try {
        if(!active_->editable()) return;
        const auto state=document_->snapshot(); const auto layout=active_->layout();
        if(!layout) return;
        const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
        if(cell.kind!=StoryKind::table_cell) throw std::invalid_argument("Place the caret inside a table");
        auto draft=find_table(*state,cell.owner); std::vector<Twips> measured(draft.columns,0);
        // Repeated headers and row fragments are occurrences, not extra columns.
        double extent=0;
        for(const auto& page:layout->pages) {
            for(const auto& value:page.rows) if(value.table==draft.id && !value.repeated) { extent=value.width; break; }
            if(extent>0) break;
        }
        const auto resolved=table_column_widths(*state,draft.id,extent);
        for(std::size_t c=0;c<draft.columns;++c) measured[c]=static_cast<Twips>(std::llround(resolved[c]));
        auto targets=active_->editor().selected_cell_stories(); if(targets.empty()) targets.push_back(cell.id);
        auto vertical=active_->editor().cell_vertical_alignment();
        std::optional<CellTextDirection> direction=find_story(*state,targets.front()).text_direction;
        for(auto target:targets) if(direction && find_story(*state,target).text_direction!=*direction) direction.reset();
        const auto first_options=find_story(*state,targets.front()).cell_options;
        CellDraft options{first_options.wrap_text,first_options.fit_text,first_options.inherit_margins};
        for(auto target:targets) {
            const auto o=find_story(*state,target).cell_options; const bool values[]{o.wrap_text,o.fit_text,o.inherit_margins};
            for(std::size_t n=0;n<3;++n) if(options[n] && *options[n]!=values[n]) options[n].reset();
        }
        const auto first_margins=cell_margins(draft,find_story(*state,targets.front()));
        MarginsDraft margins{first_margins.top,first_margins.right,first_margins.bottom,first_margins.left};
        for(auto target:targets) {
            const auto m=cell_margins(draft,find_story(*state,target)); const Twips sides[]{m.top,m.right,m.bottom,m.left};
            for(std::size_t n=0;n<4;++n) if(margins[n] && *margins[n]!=sides[n]) margins[n].reset();
        }
        auto selected=active_->table_selection();
        if(!selected) { const auto a=table_cell_address(draft,cell.id).value(); selected=TableCellRange{draft.id,a.row,a.column,a.rows,a.columns,TableSelectionKind::cells}; }
        if(!properties(draft,measured,selected,targets,vertical,direction,margins,options,presentation_,dark_,document_->checkpoint(),initial_page)) return;
        auto apply=[&](Edit& edit) {
            apply_options(edit,targets,options);
            edit.set_table_column_widths(draft.id,draft.column_widths); edit.set_table_properties(draft.id,draft.properties);
            edit.set_table_header_rows(draft.id,draft.header_rows);
            for(std::size_t r=0;r<draft.rows;++r) edit.set_table_row_height(draft.id,r,table_row_height(draft,r));
            if(vertical) for(auto target:targets) edit.set_cell_vertical_alignment(target,*vertical);
            if(direction) for(auto target:targets) edit.set_cell_text_direction(target,*direction);
            apply_margins(edit,targets,margins);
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
            Document validation(checkpoint); validation.edit("Split cell",action); (void)session_->preview(validation.snapshot());
            document_->edit(checkpoint.state->revision,"Split cell",action); active_->focus_editor(); status(); return;
        } catch(const std::exception& error) { form.error(error,presentation_); }
    } catch(const std::exception& error) { report_error(error); }
}

#endif
