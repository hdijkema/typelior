// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "property_dialog.h"
#include <fltk_utils/optional_number.h>
#include <fltk_colorchooser/color_chooser.h>
#include <turjan/render.h>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_RGB_Image.H>
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
using namespace turjan;
namespace {
std::string color_label(std::uint32_t color,typelior::Presentation& text) {
    if(color==automatic_color) return text.tr("Automatic");
    std::ostringstream value; value<<'#'<<std::hex<<std::setw(6)<<std::setfill('0')<<color; return value.str();
}
}
// Border pen settings belong to the host; the engine authors only the selected
// canonical shared edges. A closed structural range includes merged owners.
void Application::apply_table_borders() {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
    if(cell.kind!=StoryKind::table_cell) return;
    const auto& table=find_table(*state,cell.owner);const auto selected=active_->table_selection();
    const auto range=selected ? TableCellAddress{selected->row,selected->column,selected->rows,selected->columns} : table_cell_address(table,cell.id).value();
    const Twips weights[]{5,10,15,20,30,45,60,90,120};
    const auto width=table_border_weight_->value(),line=table_border_line_->value();
    if(width<0 || width>=9 || line<0 || line>=4 || table_border_scope_<0 || table_border_scope_>8) throw std::invalid_argument("Invalid table border settings");
    const CellBorder border{table_border_clear_ ? BorderLine::none : static_cast<BorderLine>(line+1),table_border_clear_ ? 0 : weights[width],table_border_color_->selected_color()};
    document_->edit(state->revision,"Table borders",[&](Edit& edit) {edit.format_table_borders(table.id,range,static_cast<BorderScope>(table_border_scope_),border);});
    active_->focus_editor();status();
}
// Change only the selected fill; mixed per-cell patterns and unselected/nested
// owners retain their authored values. Selection/history share the normal model.
void Application::apply_table_shading() {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
    if(cell.kind!=StoryKind::table_cell) return;
    auto targets=active_->editor().selected_cell_stories();if(targets.empty()) targets.push_back(cell.id);
    const auto color=table_fill_color_->selected_color();
    document_->edit(state->revision,"Cell shading",[&](Edit& edit) {for(auto id:targets) {auto shade=find_story(edit.state(),id).shading;shade.background=color;edit.set_cell_shading(id,shade);}});
    active_->focus_editor();status();
}
// All controls edit local intent. Real and small sample documents reuse the same
// canonical commands/rendering, while only accepted revision-checked OK publishes.
void Application::table_appearance_dialog() {
 try {
    using namespace typelior::property_ui;
    if(!active_->editable()) return;
    const auto checkpoint=document_->checkpoint(); const auto state=checkpoint.state;
    const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
    if(cell.kind!=StoryKind::table_cell) throw std::invalid_argument("Place the caret inside a table");
    const auto& table=find_table(*state,cell.owner); auto props=table.properties;
    const auto selected=active_->table_selection(); const auto address=table_cell_address(table,cell.id).value();
    const auto rectangle=selected ? TableCellAddress{selected->row,selected->column,selected->rows,selected->columns} : address;
    auto targets=active_->editor().selected_cell_stories(); if(targets.empty()) targets.push_back(cell.id);
    std::optional<CellShading> uniform=find_story(*state,targets.front()).shading;
    for(auto target:targets) if(uniform && find_story(*state,target).shading!=*uniform) uniform.reset();
    Dialog form(570,570,"Borders and shading",presentation_);
    auto* tabs=new Fl_Tabs(12,12,546,350);
    auto* borders=new Fl_Group(14,36,542,324); borders->copy_label(presentation_.tr("Borders").c_str());
    auto* change=new Fl_Check_Button(24,56,510,24); change->copy_label(presentation_.tr("Change borders for the selected cells").c_str());
    auto* scope=choice(180,102,320,"Apply to",presentation_);
    for(auto label:{"All borders","Outside borders","Inside borders","Top border","Right border","Bottom border","Left border","Inside horizontal","Inside vertical"}) option(*scope,presentation_.tr(label)); scope->value(0);
    auto* line=choice(180,146,180,"Line style",presentation_);
    for(auto label:{"Inherit table style","No border","Solid","Dotted","Dashed","Double"}) option(*line,presentation_.tr(label)); line->value(2);
    auto* weight=new fltk_utils::OptionalNumber(180,190,130,26); weight->copy_label(presentation_.tr("Width (pt)").c_str()); weight->copy_tooltip("Border width (pt)"); weight->range(.05,72); weight->precision(2); weight->step(.25); weight->value(.5);
    auto color=[&](int x,int y,const char* label,std::uint32_t value) {
        auto* button=new fltk_colorchooser::Button(x,y,180,28); button->copy_label(color_label(value,presentation_).c_str()); button->copy_tooltip(presentation_.tr(label).c_str());
        button->translator([this](std::string_view key) { return presentation_.tr(key); }); button->selected_color(value); return button;
    };
    auto* pen_caption=new Fl_Box(24,236,150,28); pen_caption->copy_label((presentation_.tr("Border color")+":").c_str()); pen_caption->align(FL_ALIGN_RIGHT|FL_ALIGN_INSIDE);
    auto* pen=color(180,236,"Border color",automatic_color);
    auto* reset=new Fl_Button(24,286,300,28); reset->copy_label(presentation_.tr("Restore inherited borders").c_str());
    borders->end();
    auto* shading=new Fl_Group(14,36,542,324); shading->copy_label(presentation_.tr("Shading").c_str());
    auto* fill_caption=new Fl_Box(24,68,150,28); fill_caption->copy_label((presentation_.tr("Cell fill")+":").c_str()); fill_caption->align(FL_ALIGN_RIGHT|FL_ALIGN_INSIDE);
    auto* fill=color(180,68,"Cell fill",uniform ? uniform->background : automatic_color);
    auto* pattern=choice(180,118,320,"Pattern",presentation_); option(*pattern,presentation_.tr("Keep existing"));
    for(auto label:{"Clear","Horizontal","Vertical","Diagonal up","Diagonal down","Cross","Diagonal cross","25 percent","50 percent","75 percent"}) option(*pattern,presentation_.tr(label)); pattern->value(uniform ? static_cast<int>(uniform->pattern)+1 : 0);
    auto* ink_caption=new Fl_Box(24,168,150,28); ink_caption->copy_label((presentation_.tr("Pattern color")+":").c_str()); ink_caption->align(FL_ALIGN_RIGHT|FL_ALIGN_INSIDE);
    auto* ink=color(180,168,"Pattern color",uniform ? uniform->foreground : automatic_color);
    auto* explanation=new Fl_Box(24,230,510,70); explanation->copy_label(presentation_.tr("Unchanged controls preserve each cell's existing shading. Automatic inherits the table style.").c_str()); explanation->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    shading->end();
    auto* styles=new Fl_Group(14,36,542,324); styles->copy_label(presentation_.tr("Table style").c_str());
    auto* style=choice(180,68,320,"Style",presentation_); for(auto label:{"Grid","Plain","Blue","Gray","Green"}) option(*style,presentation_.tr(label)); style->value(static_cast<int>(props.style));
    Fl_Check_Button* flags[6]{}; const char* names[]{"Header row","Total row","First column","Last column","Banded rows","Banded columns"};
    const bool values[]{props.header_row,props.total_row,props.first_column,props.last_column,props.banded_rows,props.banded_columns};
    for(int n=0;n<6;++n) { flags[n]=new Fl_Check_Button(24+(n%2)*260,126+(n/2)*44,250,26); flags[n]->copy_label(presentation_.tr(names[n]).c_str()); flags[n]->value(values[n]); }
    styles->end(); tabs->end();
    auto* preview=new Fl_Box(24,388,522,118); preview->box(FL_BORDER_BOX); preview->align(FL_ALIGN_CENTER|FL_ALIGN_INSIDE);
    bool fill_changed=false,ink_changed=false,pattern_changed=false;
    auto read_props=[&] {
        props.style=static_cast<TableStyle>(style->value());
        bool* values[]{&props.header_row,&props.total_row,&props.first_column,&props.last_column,&props.banded_rows,&props.banded_columns};
        for(int n=0;n<6;++n) *values[n]=flags[n]->value()!=0;
    };
    auto border_value=[&]() -> std::optional<CellBorder> {
        if(line->value()==0) return {};
        const auto kind=static_cast<BorderLine>(line->value()-1);
        if(kind==BorderLine::none) return CellBorder{BorderLine::none,0,automatic_color};
        const auto width=weight->value(); if(!width) throw std::invalid_argument("Enter a valid border width");
        CellBorder result{kind,static_cast<Twips>(std::llround(*width*20)),pen->selected_color()}; validate_cell_border(result); return result;
    };
    auto shade_value=[&](CellShading value) {
        if(fill_changed) value.background=fill->selected_color(); if(ink_changed) value.foreground=ink->selected_color();
        if(pattern_changed && pattern->value()>0) value.pattern=static_cast<ShadingPattern>(pattern->value()-1);
        return value;
    };
    RasterImage preview_rgb{}; std::unique_ptr<Fl_RGB_Image> preview_image; PageRenderer renderer;
    std::function<void()> refresh=[&] {
        try {
            read_props(); Document sample; ObjectId sample_id=0;
            sample.edit("Style sample",[&](Edit& edit) {
                edit.set_page({6000,3600,120,120,120,120}); sample_id=edit.insert_table(body_story,0,3,3);
                auto appearance=props; appearance.relative_width=0; appearance.left_indent=0; appearance.alignment=TableAlignment::left; edit.set_table_properties(sample_id,appearance);
                const auto owners=find_table(edit.state(),sample_id).cells;
                for(std::size_t n=0;n<owners.size();++n) {
                    const auto p=find_story(edit.state(),owners[n]).blocks.front().id; edit.insert({p,0},n<3 ? "Header" : "Text");
                    edit.set_cell_shading(owners[n],shade_value(uniform.value_or(CellShading{})));
                }
                for(std::size_t r=0;r<3;++r) edit.set_table_row_height(sample_id,r,{RowHeightRule::exact,720});
                if(change->value()) edit.format_table_borders(sample_id,{0,0,3,3},static_cast<BorderScope>(scope->value()),border_value());
            });
            const auto layout=session_->preview(sample.snapshot()); const double scale=std::min((preview->w()-16)/5760.,(preview->h()-16)/2160.);
            const double x=120-(preview->w()/scale-5760)/2, y=120-(preview->h()/scale-2160)/2;
            preview_rgb=renderer.rasterize(layout,0,x,y,preview->w(),preview->h(),scale);
            auto image=std::make_unique<Fl_RGB_Image>(preview_rgb.rgb.data(),preview_rgb.width,preview_rgb.height,3);
            preview->image(image.get()); preview_image=std::move(image); preview->copy_label(""); preview->redraw();
        } catch(const std::exception& error) { preview->image(nullptr); preview->copy_label(presentation_.tr(error.what()).c_str()); preview->redraw(); }
    };
    std::function<void()> border_change=[&] { change->value(1); pen->copy_label(color_label(pen->selected_color(),presentation_).c_str()); refresh(); };
    std::function<void()> fill_change=[&] { fill_changed=true; fill->copy_label(color_label(fill->selected_color(),presentation_).c_str()); refresh(); };
    std::function<void()> ink_change=[&] { ink_changed=true; ink->copy_label(color_label(ink->selected_color(),presentation_).c_str()); refresh(); };
    std::function<void()> pattern_change=[&] { pattern_changed=true; refresh(); };
    std::function<void()> reset_change=[&] { change->value(1); line->value(0); refresh(); };
    std::function<void()> style_change=[&] { if(style->value()>1) { flags[0]->value(1); flags[4]->value(1); } refresh(); };
    on_change(*change,refresh); on_change(*scope,border_change); on_change(*line,border_change); on_change(*weight,border_change); on_change(*pen,border_change);
    on_change(*fill,fill_change); on_change(*ink,ink_change); on_change(*pattern,pattern_change); on_change(*reset,reset_change); on_change(*style,style_change);
    for(auto* flag:flags) on_change(*flag,refresh);
    form.show(presentation_,dark_); refresh();
    while(form.accepted()) try {
        read_props(); const auto border=change->value() ? border_value() : std::optional<CellBorder>{};
        auto apply=[&](Edit& edit) {
            edit.set_table_properties(table.id,props);
            if(change->value()) edit.format_table_borders(table.id,rectangle,static_cast<BorderScope>(scope->value()),border);
            if(fill_changed || ink_changed || pattern_changed) for(auto target:targets) edit.set_cell_shading(target,shade_value(find_story(edit.state(),target).shading));
        };
        Document validation(checkpoint); validation.edit("Table appearance",apply); (void)session_->preview(validation.snapshot());
        document_->edit(state->revision,"Table appearance",apply); preview->image(nullptr); active_->focus_editor(); status(); return;
    } catch(const std::exception& error) { form.error(error,presentation_); }
    preview->image(nullptr);
 } catch(const std::exception& error) { report_error(error); }
}
#endif
