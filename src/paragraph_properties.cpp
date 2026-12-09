// SPDX-License-Identifier: LGPL-3.0-or-later
#include "paragraph_properties.h"
#include "style_properties.h"
#include "property_dialog.h"
#include "style_preview.h"
#include "formatting.h"
#include <fltk_utils/optional_number.h>
#include <limits>
#include <FL/Fl_Box.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Tabs.H>
#include <algorithm>
#include <array>
#include <cmath>
namespace typelior {
using namespace turjan;
using namespace property_ui;
// Physical presentation units never enter the engine. Three centimeter decimals
// roundtrip integer twips; unedited spinner values retain full precision and
// edited values round once at the canonical boundary.
static std::optional<Twips> measure(const fltk_utils::OptionalNumber& field,double factor,bool signed_value=false) {
    const auto value=field.value(); if(!value) return {};
    const auto rounded=std::round(*value*factor);
    if(rounded<(signed_value ? std::numeric_limits<Twips>::min() : 0) || rounded>std::numeric_limits<Twips>::max()) throw std::invalid_argument("Paragraph measurement is out of range");
    return static_cast<Twips>(rounded);
}

// Direct/style workflows share two native tabs, one local draft and one preview.
// Nested Tabs cannot mutate the caller before this editor's validated OK.
bool edit_paragraph_properties(NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark, bool selection) {
    auto current=draft;
    Dialog form(560,555,selection ? "Paragraph formatting" : "Style paragraph",text);
    auto section=[&](int y,const char* label) {
        auto* title=new Fl_Box(24,y,108,18); title->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE); title->copy_label(text.tr(label).c_str());
        auto* rule=new Fl_Box(132,y+9,404,1); rule->box(FL_DOWN_FRAME);
    };
    auto* pages=new Fl_Tabs(12,12,536,320);
    auto* spacing_page=new Fl_Group(14,36,532,294); spacing_page->copy_label(text.tr("Indents and spacing").c_str());
    section(46,"General");
    auto* alignment=choice(130,70,160,"Alignment",text);
    for(auto label : {selection ? "Keep existing" : "Inherit","Left","Center","Right","Justified"}) option(*alignment,text.tr(label));
    alignment->value(current.layout.alignment ? static_cast<int>(*current.layout.alignment)+1 : 0);
    auto number=[&](int x,int y,const char* label,std::optional<Twips> value,double factor,bool signed_value=false) {
        auto* field=new fltk_utils::OptionalNumber(x,y,82,24); field->copy_label(text.tr(label).c_str()); field->copy_tooltip(text.tr(label).c_str());
        field->range(signed_value ? std::numeric_limits<Twips>::min()/factor : 0,std::numeric_limits<Twips>::max()/factor); field->step(factor==20 ? 1 : .1);
        field->value(value ? std::optional<double>{*value/factor} : std::nullopt); return field;
    };
    constexpr double cm=1440./2.54;
    section(114,"Indents");
    auto* left=number(130,138,"Left (cm)",current.layout.left_indent,cm,true);
    auto* right=number(130,170,"Right (cm)",current.layout.right_indent,cm,true);
    auto* special=choice(318,138,130,"Special",text); special->copy_tooltip(text.tr("First line mode").c_str());
    for(auto label : {selection ? "Keep existing" : "Inherit","None","First line","Hanging"}) option(*special,text.tr(label));
    const auto first=current.layout.first_line_indent;
    special->value(!first ? 0 : *first==0 ? 1 : *first>0 ? 2 : 3);
    const auto magnitude=first ? std::abs(static_cast<std::int64_t>(*first)) : 0;
    auto* first_by=number(454,170,"By (cm)",first && magnitude<=INT32_MAX ? std::optional{static_cast<Twips>(magnitude)} : std::nullopt,cm);
    first_by->copy_tooltip(text.tr("First line (cm)").c_str());
    section(214,"Spacing");
    auto* before=number(130,238,"Before (pt)",current.layout.space_before,20);
    auto* after=number(130,270,"After (pt)",current.layout.space_after,20);
    auto* line_mode=choice(318,238,130,"Line spacing",text);
    line_mode->copy_tooltip(text.tr("Line spacing").c_str());
    for(auto label : {selection ? "Keep existing" : "Inherit","Single","1.5 lines","Double","At least","Exactly","Multiple"}) option(*line_mode,text.tr(label));
    const auto initial=current.layout.line_spacing;
    int mode=0;
    if(initial) {
        mode=initial->rule==LineSpacingRule::at_least ? 4 : initial->rule==LineSpacingRule::exact ? 5 :
            initial->value==240 ? 1 : initial->value==360 ? 2 : initial->value==480 ? 3 : 6;
    }
    line_mode->value(mode);
    auto* line_amount=new fltk_utils::OptionalNumber(454,270,82,24); line_amount->parent()->redraw();
                line_amount->copy_label(text.tr("At").c_str());
    line_amount->copy_tooltip(text.tr("Line spacing amount").c_str());
    int amount_unit=initial && initial->rule!=LineSpacingRule::multiple ? 1 : 0;
    line_amount->range(0,32760); line_amount->precision(6); line_amount->step(.05);
    line_amount->value(initial ? std::optional<double>{initial->value/(amount_unit ? 20. : 240.)} : std::nullopt);
    auto* contextual=boolean(28,300,504,"No space between paragraphs of the same style",current.layout.contextual_spacing,text);
    spacing_page->end();
    auto* flow_page=new Fl_Group(14,36,532,294); flow_page->copy_label(text.tr("Text flow").c_str());
    section(46,"Pagination");
    auto* widow=boolean(28,74,504,"Widow and orphan control",current.layout.widow_control,text);
    auto* keep_next=boolean(28,100,504,"Keep with next",current.layout.keep_with_next,text);
    auto* keep_lines=boolean(28,126,504,"Keep lines together",current.layout.keep_lines,text);
    auto* page_break=boolean(28,152,504,"Page break before",current.layout.page_break_before,text);
    if(selection) page_break->copy_tooltip(text.tr("Click or Space: keep existing, on, off. A gray dash keeps each paragraph's value.").c_str());
    flow_page->end(); pages->end(); pages->value(spacing_page);
    auto* note=new Fl_Box(24,340,512,32); note->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    note->copy_label(text.tr(selection ? "Empty values and a gray dash keep existing formatting." :
        "Empty values and a gray dash inherit from the base style.").c_str());
    section(380,"Preview");
    auto* preview=new Fl_Box(24,402,512,96); preview->box(FL_BORDER_BOX);
    StylePreview rendering(*preview,true);
    auto read=[&] {
        auto value=current;
        value.layout.alignment=alignment->value() ? std::optional{static_cast<Alignment>(alignment->value()-1)} : std::nullopt;
        value.layout.left_indent=measure(*left,cm,true); value.layout.right_indent=measure(*right,cm,true);
        value.layout.space_before=measure(*before,20); value.layout.space_after=measure(*after,20);
        value.layout.first_line_indent.reset();
        if(special->value()==1) value.layout.first_line_indent=0;
        else if(special->value()>=2) {
            const auto amount=measure(*first_by,cm);
            if(!amount) throw std::invalid_argument("Enter an indent amount in centimeters");
            value.layout.first_line_indent=special->value()==2 ? *amount : -*amount;
        }
        value.layout.line_spacing.reset();
        const int mode=line_mode->value();
        if(mode>=1 && mode<=3) value.layout.line_spacing=LineSpacing{LineSpacingRule::multiple,mode==1 ? 240 : mode==2 ? 360 : 480};
        else if(mode>=4) {
            const auto amount=measure(*line_amount,mode==6 ? 240 : 20);
            if(!amount) throw std::invalid_argument("Enter a line-spacing amount");
            value.layout.line_spacing=LineSpacing{mode==4 ? LineSpacingRule::at_least : mode==5 ? LineSpacingRule::exact : LineSpacingRule::multiple,*amount};
        }
        value.layout.keep_with_next=optional(*keep_next); value.layout.keep_lines=optional(*keep_lines);
        value.layout.widow_control=optional(*widow);
        value.layout.contextual_spacing=optional(*contextual);
        value.layout.page_break_before=optional(*page_break); return value;
    };
    std::function<void()> update=[&] {
        if(special->value()>=2) first_by->activate(); else first_by->deactivate();
        if(line_mode->value()>=4) line_amount->activate(); else line_amount->deactivate();
        try { rendering.update(style_draft_values(state,read())); }
        catch(const std::exception& error) { preview->image(nullptr); preview->copy_label(text.tr(error.what()).c_str()); }
    };
    std::function<void()> change_line_mode=[&] {
        try {
            const auto mode=line_mode->value();
            if(mode>=1 && mode<=3) {
                amount_unit=0; line_amount->range(0,32760);
                line_amount->value(mode==1 ? 1. : mode==2 ? 1.5 : 2.);
                line_amount->parent()->redraw();
                line_amount->copy_label(text.tr("At (lines)").c_str());
            } else if(mode>=4) {
                const int next_unit=mode==6 ? 0 : 1;
                if(next_unit!=amount_unit || std::string_view(line_amount->input().value()).empty()) {
                    line_amount->range(0,32760);
                    line_amount->value(next_unit ? std::clamp(style_draft_values(state,current).character.size/20.,.05,1638.) : 1.);
                }
                amount_unit=next_unit;
                line_amount->range(1./(next_unit ? 20 : 240),32760./(next_unit ? 20 : 240));
                line_amount->step(next_unit ? 1 : .05);
                line_amount->parent()->redraw();
                line_amount->copy_label(text.tr(next_unit ? "At (pt)" : "At (lines)").c_str());
            }
            update();
        } catch(const std::exception& error) {
            preview->image(nullptr); preview->copy_label(text.tr(error.what()).c_str());
        }
    };
    for(auto* field : std::array<Fl_Widget*,13>{alignment,left,right,special,first_by,before,after,page_break,line_amount,widow,keep_next,keep_lines,contextual}) on_change(*field,update);
    on_change(*line_mode,change_line_mode);
    auto* tabs=new Fl_Button(24,509,100,28); tabs->copy_label(text.tr("Tabs...").c_str());
    std::function<void()> edit_tabs=[&] {
        try { auto value=read(); if(edit_tab_properties(value,state,text,dark,selection)) current.layout.tabs=value.layout.tabs; update(); }
        catch(const std::exception& error) { fl_alert("%s",text.tr(error.what()).c_str()); }
    };
    on_change(*tabs,edit_tabs);
    form.show(text,dark); preview->color(FL_WHITE); alignment->take_focus(); change_line_mode();
    while(form.accepted()) {
        try { auto value=read(); rendering.update(style_draft_values(state,value)); draft.layout=value.layout; return true; }
        catch(const std::exception& error) { form.error(error,text); }
    }
    return false;
}

// Left tab stops have explicit set/delete/clear actions; inheritance is separate
// from an explicitly empty list. All mutations stay inside this nested draft.
bool edit_tab_properties(NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark, bool selection) {
    Dialog form(450,385,selection ? "Tabs" : "Style tabs",text);
    auto inherited = draft; inherited.layout.tabs.reset();
    const auto base = style_draft_values(state, inherited).layout.tabs;
    auto values = draft.layout.tabs.value_or(base);
    auto* inherit = new Fl_Check_Button(24, 20, 400, 28); inherit->copy_label(text.tr(selection ? "Keep existing tab stops" : "Use tabs from base style").c_str()); inherit->value(!draft.layout.tabs);
    auto* position = input(150, 68, 125, "Position (pt)", text);
    auto* stops = new Fl_Hold_Browser(24, 112, 250, 170);
    auto* set = new Fl_Button(294, 112, 130, 28); set->copy_label(text.tr("Set").c_str());
    auto* remove = new Fl_Button(294, 154, 130, 28); remove->copy_label(text.tr("Delete").c_str());
    auto* clear = new Fl_Button(294, 196, 130, 28); clear->copy_label(text.tr("Clear all").c_str());
    auto* label = new Fl_Box(24, 292, 400, 28); label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE); label->copy_label(text.tr("Left-aligned tab stops").c_str());
    std::function<void()> refresh = [&] {
        stops->clear();
        for (auto value : inherit->value() ? base : values) stops->add(point_text(value).c_str());
        for (auto* field : {static_cast<Fl_Widget*>(position), static_cast<Fl_Widget*>(stops), static_cast<Fl_Widget*>(set), static_cast<Fl_Widget*>(remove), static_cast<Fl_Widget*>(clear)}) {
            if (inherit->value()) field->deactivate(); else field->activate();
        }
    };
    std::function<void()> select = [&] { if (stops->value() > 0) position->value(point_text(values.at(static_cast<std::size_t>(stops->value() - 1))).c_str()); };
    std::function<void()> add = [&] {
        try {
            const auto value = parse_points(position->value());
            if (!value || *value <= 0) throw std::invalid_argument("Enter a positive tab position in points");
            auto at = std::lower_bound(values.begin(), values.end(), *value);
            if (at == values.end() || *at != *value) values.insert(at, *value);
            refresh();
        } catch (const std::exception& error) { fl_alert("%s", text.tr(error.what()).c_str()); }
    };
    std::function<void()> erase = [&] { if (stops->value() > 0) values.erase(values.begin() + stops->value() - 1); refresh(); };
    std::function<void()> erase_all = [&] { values.clear(); refresh(); };
    on_change(*inherit, refresh); on_change(*stops, select); on_change(*set, add); on_change(*remove, erase); on_change(*clear, erase_all);
    form.show(text, dark); refresh(); inherit->take_focus();
    while (form.accepted()) {
        try {
            auto value = draft;
            if (inherit->value()) value.layout.tabs.reset(); else value.layout.tabs = values;
            (void)style_draft_values(state, value); draft.layout.tabs = value.layout.tabs; return true;
        } catch (const std::exception& error) { form.error(error, text); }
    }
    return false;
}
}
