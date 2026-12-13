// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_properties.h"
#include "paragraph_properties.h"
#include "property_dialog.h"
#include "style_preview.h"
#include "font_chooser.h"
#include <fltk_fontchooser/font_chooser.h>
#include <fltk_colorchooser/color_chooser.h>
#include "formatting.h"
#include "presentation.h"
#include <fltk_tristate_check_button.h>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Output.H>
#include <FL/Fl_SVG_Image.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>
#include <algorithm>
#include <array>
#include <charconv>
#include <iomanip>
#include <sstream>
#include <functional>

namespace typelior {
using namespace turjan;
// Temporary identity is confined to this owned preview copy, never persisted.
ParagraphStyle style_draft_values(const Snapshot& state, const NamedStyle& draft) {
    auto copy = *state;
    auto value = draft;
    if (!value.id) value.id = UINT64_MAX;
    std::erase_if(copy.styles.write(), [&](const auto& entry) { return entry.id == value.id; });
    copy.styles.push_back(value);
    return resolve_named_style(copy, value.id);
}
namespace {
using namespace property_ui;
// Empty colors inherit/keep; auto is an explicit automatic ink/no-highlight value.
std::string color_text(std::optional<std::uint32_t> value) {
    if (!value) return {};
    if (*value == automatic_color) return "auto";
    std::ostringstream out; out << '#' << std::hex << std::setfill('0') << std::setw(6) << *value; return out.str();
}
// Word's Font page is composed from native controls. The family component's
// expanded mode keeps one catalog/selection authority across ribbon and dialog.
bool font_dialog(NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark, bool selection) {
    std::vector<std::unique_ptr<Fl_SVG_Image>> samples;
    Dialog form(540,510,selection ? "Font" : "Style font",text);
    auto* tabs = new Fl_Tabs(12,12,516,438);
    auto* page = new Fl_Group(14,36,512,412); page->copy_label(text.tr("Font").c_str());
    auto caption = [&](int x,int y,int width,const char* label) {
        auto* box = new Fl_Box(x,y,width,18); box->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE); box->copy_label(text.tr(label).c_str());
    };
    caption(32,50,232,"Font"); caption(278,50,104,"Font style"); caption(396,50,112,"Size (pt)");
    auto* font = new Fl_Font_Chooser(32,70,232,128); font->copy_tooltip(text.tr("Font family").c_str());
    configure_font_chooser(*font,text,true); font->expanded(true);
    if (selection) { auto choices = font->fonts(); choices[0] = text.tr("Keep existing"); font->fonts(std::move(choices)); }
    font->value(0);
    if (draft.character.family) {
        font->value(-1);
        for (std::size_t i = 0; i < font_families().size(); ++i) if (*draft.character.family == font_families()[i]) font->value(static_cast<int>(i)+1);
    }
    auto* face = new Fl_Output(278,70,104,24);
    auto* faces = new Fl_Hold_Browser(278,94,104,104); faces->copy_tooltip(text.tr("Font style").c_str());
    for (auto* label : {"Regular","Italic","Bold","Bold Italic"}) faces->add(text.tr(label).c_str());
    auto bold = draft.character.bold, italic = draft.character.italic;
    if (bold && italic) { const auto row = (*bold ? 2 : 0)+(*italic ? 1 : 0)+1; faces->value(row); face->value(faces->text(row)); }
    auto* size = new Fl_Input(396,70,112,24); size->copy_tooltip(text.tr("Size (pt)").c_str()); size->value(point_text(draft.character.size).c_str());
    auto* sizes = new Fl_Hold_Browser(396,94,112,104); sizes->copy_tooltip(text.tr("Point sizes").c_str());
    for (auto* value : font_point_sizes) sizes->add(value);
    caption(32,208,148,"Text color"); caption(196,208,148,"Underline"); caption(360,208,148,"Underline color");
    auto ink = draft.character.color, line_color = draft.character.underline_color;
    auto* ink_picker = new fltk_colorchooser::Button(32,228,148,24); ink_picker->copy_tooltip(text.tr("Text color").c_str());
    auto* underline = new Fl_Choice(196,228,148,24); underline->copy_tooltip(text.tr("Underline").c_str());
    auto* line_picker = new fltk_colorchooser::Button(360,228,148,24); line_picker->copy_tooltip(text.tr("Underline color").c_str());
    for (auto* picker : {ink_picker,line_picker}) picker->translator([&text](std::string_view id) { return text.tr(id); });
    const std::array<TextLine,18> lines{TextLine::none,TextLine::words,TextLine::single,TextLine::double_line,TextLine::thick,
        TextLine::dotted,TextLine::dotted_heavy,TextLine::dashed,TextLine::dashed_heavy,TextLine::long_dash,TextLine::long_dash_heavy,
        TextLine::dash_dot,TextLine::dash_dot_heavy,TextLine::dash_dot_dot,TextLine::dash_dot_dot_heavy,TextLine::wave,TextLine::wave_heavy,TextLine::double_wave};
    option(*underline,text.tr(selection ? "Keep existing" : "Inherit"));
    underline->value(0);
    const char* names[]{"None","Words only","Single","Double","Thick","Dotted","Heavy dotted","Dashed","Heavy dashed","Long dash",
        "Heavy long dash","Dot dash","Heavy dot dash","Dot dot dash","Heavy dot dot dash","Wave","Heavy wave","Double wave"};
    for (std::size_t i = 0; i < lines.size(); ++i) {
        option(*underline,text.tr(names[i]));
        if (draft.character.underline == lines[i]) underline->value(static_cast<int>(i)+1);
        if (i < 2) continue;
        const bool heavy = i == 4 || i == 6 || i == 8 || i == 10 || i == 12 || i == 14 || i == 16;
        std::string path;
        if (i >= 15) {
            path = "<path d='M1 7 Q5 1 9 7 T17 7 T25 7 T33 7 T41 7 T49 7 T57 7 T65 7 T73 7 T81 7'/>";
            if (i == 17) path += "<path d='M1 12 Q5 6 9 12 T17 12 T25 12 T33 12 T41 12 T49 12 T57 12 T65 12 T73 12 T81 12'/>";
        } else {
            const char* dash = i == 5 || i == 6 ? "1 3" : i == 7 || i == 8 ? "6 3" : i == 9 || i == 10 ? "12 4" :
                i == 11 || i == 12 ? "7 3 1 3" : i == 13 || i == 14 ? "7 3 1 3 1 3" : "";
            path = "<path d='M1 7 H83' stroke-dasharray='"+std::string(dash)+"'/>";
            if (i == 3) path += "<path d='M1 11 H83'/>";
        }
        const auto svg = "<svg xmlns='http://www.w3.org/2000/svg' width='84' height='16'><g fill='none' stroke='"+
            std::string(dark ? "#eeeeee" : "#202020")+"' stroke-width='"+(heavy ? "2" : "1")+"'>"+path+"</g></svg>";
        samples.push_back(std::make_unique<Fl_SVG_Image>(nullptr,svg.c_str()));
        auto& item = const_cast<Fl_Menu_Item*>(underline->menu())[i+1]; item.image(samples.back().get());
    }
    auto section = [&](int y,const char* label) {
        caption(24,y-9,90,label); auto* rule = new Fl_Box(116,y,392,1); rule->box(FL_DOWN_FRAME);
    };
    section(270,"Effects");
    const auto old_strike = draft.character.strike;
    const auto old_script = draft.character.script;
    auto* strike = boolean(28,282,172,"Strikethrough",old_strike ? std::optional{*old_strike == TextLine::single} : std::nullopt,text);
    auto* double_strike = boolean(28,304,172,"Double strikethrough",old_strike ? std::optional{*old_strike == TextLine::double_line} : std::nullopt,text);
    auto* super = boolean(28,326,172,"Superscript",old_script ? std::optional{*old_script == ScriptPosition::superscript} : std::nullopt,text);
    auto* sub = boolean(28,348,172,"Subscript",old_script ? std::optional{*old_script == ScriptPosition::subscript} : std::nullopt,text);
    auto* shadow = boolean(210,282,136,"Shadow",draft.character.shadow,text);
    auto* outline = boolean(210,304,136,"Outline",draft.character.outline,text);
    auto* emboss = boolean(210,326,136,"Emboss",draft.character.emboss,text);
    auto* engrave = boolean(210,348,136,"Engrave",draft.character.engrave,text);
    auto* small = boolean(372,282,136,"Small caps",draft.character.small_caps,text);
    auto* caps = boolean(372,304,136,"All caps",draft.character.all_caps,text);
    auto* hidden = boolean(372,326,136,"Hidden",draft.character.hidden,text);
    if (selection) for (auto* check : {strike,double_strike,super,sub,shadow,outline,emboss,engrave,small,caps,hidden})
        check->copy_tooltip(text.tr("Gray dash keeps existing selected values; on/off explicitly changes them.").c_str());
    section(386,"Preview");
    auto* preview = new Fl_Box(32,402,476,38); preview->box(FL_BORDER_BOX);
    StylePreview rendering(*preview,false);
    page->end();
    auto* advanced = new Fl_Group(14,36,512,412); advanced->copy_label(text.tr("Advanced").c_str());
    section(58,"Character spacing");
    auto* scale = new Fl_Input_Choice(154,80,132,24); scale->copy_label(text.tr("Scale (%)").c_str()); scale->copy_tooltip(text.tr("Scale (%)").c_str());
    for(auto* value : {"33","50","66","80","90","95","100","110","125","150","200"}) scale->add(value);
    scale->value(draft.character.scale_percent ? std::to_string(*draft.character.scale_percent).c_str() : "");
    auto* spacing = choice(154,114,150,"Spacing",text); spacing->copy_tooltip(text.tr("Character spacing").c_str());
    auto* spacing_by = input(412,114,96,"By (pt)",text); spacing_by->copy_tooltip(text.tr("Spacing amount (pt)").c_str());
    auto* position = choice(154,148,150,"Position",text); position->copy_tooltip(text.tr("Text position").c_str());
    auto* position_by = input(412,148,96,"By (pt)",text); position_by->copy_tooltip(text.tr("Position amount (pt)").c_str());
    for(auto* field : {spacing,position}) {
        option(*field,text.tr(selection ? "Keep existing" : "Inherit")); option(*field,text.tr("Normal"));
    }
    option(*spacing,text.tr("Expanded")); option(*spacing,text.tr("Condensed"));
    option(*position,text.tr("Raised")); option(*position,text.tr("Lowered"));
    auto signed_value=[](Fl_Choice& field,Fl_Input& magnitude,std::optional<Twips> value) {
        field.value(!value ? 0 : *value==0 ? 1 : *value>0 ? 2 : 3);
        magnitude.value(value && *value ? point_text(std::optional<Twips>{*value>0 ? *value : -*value}).c_str() : "");
    };
    signed_value(*spacing,*spacing_by,draft.character.tracking);
    signed_value(*position,*position_by,draft.character.baseline_raise);
    section(200,"Kerning");
    auto* kerning = choice(154,224,150,"Kerning",text); kerning->copy_tooltip(text.tr("Kerning policy").c_str());
    for(auto* value : {selection ? "Keep existing" : "Inherit","Font default","Off","From size"}) option(*kerning,text.tr(value));
    kerning->value(draft.character.kerning ? static_cast<int>(*draft.character.kerning)+1 : 0);
    auto* minimum = input(412,224,96,"From (pt)",text); minimum->copy_tooltip(text.tr("Kerning minimum (pt)").c_str());
    minimum->value(point_text(draft.character.kerning_minimum).c_str());
    caption(24,260,126,"OpenType features");auto* open_type_rule=new Fl_Box(158,268,350,1);open_type_rule->box(FL_DOWN_FRAME);
    auto* ligatures=choice(154,288,354,"Ligatures",text);ligatures->copy_tooltip(text.tr("Ligature policy").c_str());
    option(*ligatures,text.tr(selection ? "Keep existing" : "Inherit"));
    const char* ligature_labels[]{"None","Standard","Contextual","Standard and contextual",
        "Historical","Standard and historical","Contextual and historical","Standard, contextual and historical",
        "Discretionary","Standard and discretionary","Contextual and discretionary","Standard, contextual and discretionary",
        "Historical and discretionary","Standard, historical and discretionary","Contextual, historical and discretionary","All ligatures"};
    for(const auto* label:ligature_labels) option(*ligatures,text.tr(label));
    ligatures->value(draft.character.ligatures && *draft.character.ligatures!=LigatureMode::font_default ? 1+static_cast<int>(*draft.character.ligatures) : 0);
    auto* note = new Fl_Box(32,326,476,38); note->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    note->copy_label(text.tr(selection ? "Empty values keep existing selected formatting. Spacing and position are in points." :
        "Empty values inherit from the base style. Spacing and position are in points.").c_str());
    section(386,"Preview");
    auto* advanced_preview = new Fl_Box(32,402,476,38); advanced_preview->box(FL_BORDER_BOX);
    StylePreview advanced_rendering(*advanced_preview,false);
    advanced->end(); tabs->end(); tabs->value(page);
    auto read = [&] {
        auto value = draft;
        if (std::string(font->input().value()) != font->family()) throw std::invalid_argument("Select an installed font");
        if (!font->value()) value.character.family.reset();
        else if (font->value() > 0) value.character.family = font_families().at(static_cast<std::size_t>(font->value()-1));
        value.character.size = parse_points(size->value());
        if (value.character.size && (*value.character.size < 20 || *value.character.size > 4000)) throw std::invalid_argument("Font size must be 1 to 200 points");
        value.character.bold = bold; value.character.italic = italic;
        value.character.underline = underline->value() > 0 ? std::optional{lines[static_cast<std::size_t>(underline->value()-1)]} : std::nullopt;
        value.character.strike = strike->state() == Check::State::mixed ? std::nullopt :
            std::optional{strike->state() == Check::State::on ? TextLine::single : double_strike->state() == Check::State::on ? TextLine::double_line : TextLine::none};
        value.character.script = super->state() == Check::State::mixed ? std::nullopt :
            std::optional{super->state() == Check::State::on ? ScriptPosition::superscript : sub->state() == Check::State::on ? ScriptPosition::subscript : ScriptPosition::normal};
        value.character.color = ink; value.character.underline_color = line_color;
        value.character.shadow = optional(*shadow); value.character.outline = optional(*outline);
        value.character.emboss = optional(*emboss); value.character.engrave = optional(*engrave);
        value.character.small_caps = optional(*small); value.character.all_caps = optional(*caps); value.character.hidden = optional(*hidden);
        std::string_view percent(scale->value());
        value.character.scale_percent.reset();
        if(!percent.empty()) {
            if(percent.back()=='%') percent.remove_suffix(1);
            std::int32_t parsed=0; const auto result=std::from_chars(percent.data(),percent.data()+percent.size(),parsed);
            if(result.ec!=std::errc{} || result.ptr!=percent.data()+percent.size() || parsed<1 || parsed>1000)
                throw std::invalid_argument("Scale must be an integer from 1 to 1000 percent");
            value.character.scale_percent=parsed;
        }
        auto read_signed=[&](Fl_Choice& field,Fl_Input& magnitude) -> std::optional<Twips> {
            if(!field.value()) return {};
            if(field.value()==1) return 0;
            const auto amount=parse_points(magnitude.value());
            if(!amount || *amount<0) throw std::invalid_argument("Enter a nonnegative amount in points");
            return field.value()==2 ? *amount : -*amount;
        };
        value.character.tracking=read_signed(*spacing,*spacing_by);
        value.character.baseline_raise=read_signed(*position,*position_by);
        value.character.kerning=kerning->value() ? std::optional{static_cast<KerningMode>(kerning->value()-1)} : std::nullopt;
        value.character.kerning_minimum=parse_points(minimum->value());
        value.character.ligatures=ligatures->value() ? std::optional{static_cast<LigatureMode>(ligatures->value()-1)} : std::nullopt;
        // The marker is a separate ribbon command. Preserve its existing patch.
        return value;
    };
    std::function<void()> update = [&] {
        auto color_label = [&](fltk_colorchooser::Button& picker,std::optional<std::uint32_t> color) {
            picker.selected_color(color.value_or(automatic_color));
            picker.copy_label(text.tr(!color ? selection ? "Keep existing" : "Inherit" : *color == automatic_color ? "Automatic" : color_text(color)).c_str());
        };
        color_label(*ink_picker,ink); color_label(*line_picker,line_color);
        if (underline->value() == 1) line_picker->deactivate(); else line_picker->activate();
        sizes->value(0);
        for (int i = 1; i <= sizes->size(); ++i) if (std::string_view(size->value()) == sizes->text(i)) { sizes->value(i); break; }
        if(spacing->value()>=2) spacing_by->activate(); else spacing_by->deactivate();
        if(position->value()>=2) position_by->activate(); else position_by->deactivate();
        if(kerning->value()==0 || kerning->value()==3) minimum->activate(); else minimum->deactivate();
        try {
            const auto resolved=style_draft_values(state,read());
            rendering.update(resolved); advanced_rendering.update(resolved,"office affinity fi fl st");
        } catch (const std::exception& error) {
            for(auto* widget : {preview,advanced_preview}) { widget->image(nullptr); widget->copy_label(text.tr(error.what()).c_str()); }
        }
    };
    std::function<void()> pick_face = [&] {
        if (faces->value() < 1) return;
        bold = faces->value() >= 3; italic = faces->value() == 2 || faces->value() == 4;
        face->value(faces->text(faces->value())); update();
    };
    std::function<void()> pick_size = [&] { if (sizes->value()) size->value(sizes->text(sizes->value())); update(); };
    std::function<void()> pick_ink = [&] { ink = ink_picker->selected_color(); update(); };
    std::function<void()> pick_line = [&] { line_color = line_picker->selected_color(); update(); };
    on_change(*faces,pick_face); on_change(*sizes,pick_size); on_change(*ink_picker,pick_ink); on_change(*line_picker,pick_line);
    for (auto* field : std::array<Fl_Widget*,6>{font,size,underline,shadow,outline,hidden}) on_change(*field,update);
    for(auto* field : std::array<Fl_Widget*,6>{scale,spacing,spacing_by,position,position_by,kerning}) on_change(*field,update);
    on_change(*minimum,update);
    on_change(*ligatures,update);
    std::array<std::function<void()>,8> pairs;
    int pair_index = 0;
    auto pair = [&](Check* a,Check* b,bool one_property) {
        for (int i = 0; i < 2; ++i) {
            auto* changed = i ? b : a; auto* other = i ? a : b;
            auto& action = pairs[static_cast<std::size_t>(pair_index++)];
            action = [&,changed,other,one_property] {
                if (changed->state() == Check::State::on) other->state(Check::State::off);
                else if (one_property) {
                    if (changed->state() == Check::State::mixed) other->state(Check::State::mixed);
                    else if (other->state() == Check::State::mixed) other->state(Check::State::off);
                }
                update();
            };
            on_change(*changed,action);
        }
    };
    pair(strike,double_strike,true); pair(super,sub,true); pair(emboss,engrave,false); pair(small,caps,false);
    auto* reset = new Fl_Button(24,464,160,28); reset->copy_label(text.tr(selection ? "Keep existing" : "Use base formatting").c_str());
    std::function<void()> reset_font = [&] {
        font->value(0); size->value(""); sizes->value(0); faces->value(0); face->value(""); bold.reset(); italic.reset();
        underline->value(0); ink.reset(); line_color.reset();
        scale->value(""); spacing->value(0); spacing_by->value(""); position->value(0); position_by->value("");
        kerning->value(0); minimum->value("");
        ligatures->value(0);
        for (auto* check : {strike,double_strike,super,sub,shadow,outline,emboss,engrave,small,caps,hidden}) check->state(Check::State::mixed);
        update();
    };
    on_change(*reset,reset_font);
    form.show(text,dark); preview->color(FL_WHITE); advanced_preview->color(FL_WHITE); font->input().take_focus(); update();
    while (form.accepted()) {
        try { const auto value = read(); rendering.update(style_draft_values(state,value)); draft.character = value.character; return true; }
        catch (const std::exception& error) { form.error(error,text); }
    }
    return false;
}


}

bool edit_style_properties(StylePropertyPage page, NamedStyle& draft, const Snapshot& state, Presentation& text, bool dark, bool selection) {
    switch (page) {
    case StylePropertyPage::font: return font_dialog(draft, state, text, dark,selection);
    case StylePropertyPage::paragraph: return edit_paragraph_properties(draft,state,text,dark,selection);
    case StylePropertyPage::tabs: return edit_tab_properties(draft,state,text,dark,selection);
    }
    throw std::invalid_argument("Unknown style property page");
}
} // namespace typelior
