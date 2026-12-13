// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_chooser.h"
#include "ribbon_icons.h"
#include <fltk_utils/modeless_popup.h>
#include <fltk_fontchooser/font_chooser.h>
#include <fltk_colorchooser/color_chooser.h>
#include <fltk_toolbar_svg.h>
#include <fltk_css_widgets.h>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Button.H>
#include <algorithm>
using namespace turjan;

// Every action rechecks the borrowed source widget, revision and structural
// selection. A delayed click cannot format a different view/range or new source.
bool Application::table_toolbar_target() {
    if(!table_toolbar_source_ || table_toolbar_source_->deleted()) return false;
    auto* source=static_cast<fltk_writer::Fl_Paged_Writer_View*>(table_toolbar_source_->widget());
    if(!source->layout() || source->layout()->document->revision!=table_toolbar_revision_) return false;
    const auto now=source->table_selection();
    if(!now || !table_toolbar_selection_ || *now!=*table_toolbar_selection_) return false;
    active_=source;return true;
}
void Application::update_table_toolbar() {
    if(table_toolbar_ && table_toolbar_->shown() && !table_toolbar_target()) table_toolbar_->hide();
}
// The generic utility owns modeless lifetime/dismissal; this module supplies
// existing host commands and reuses the shared font, size, palette and SVG UI.
void Application::show_table_toolbar(fltk_writer::Fl_Paged_Writer_View& source,const fltk_writer::TableContext& context) {
    if(!context.selection || !source.window()) return;
    active_=&source;status();
    if(!table_toolbar_) {
        auto* current=Fl_Group::current();Fl_Group::current(nullptr);
        table_toolbar_=std::make_unique<fltk_utils::ModelessPopup>(470,80);
        table_toolbar_->begin();
        table_toolbar_font_=new Fl_Font_Chooser(8,7,192,27);typelior::configure_font_chooser(*table_toolbar_font_,presentation_);
        table_toolbar_font_->callback([](Fl_Widget* widget,void* context) {
            auto& app=*static_cast<Application*>(context);if(!app.table_toolbar_target()) return;
            typelior::ParagraphFormatPatch patch;patch.family=static_cast<Fl_Font_Chooser*>(widget)->family();
            app.table_toolbar_->hide();app.formatting(patch);
        },this);
        table_toolbar_size_=new Fl_Input_Choice(205,7,64,27);typelior::configure_font_sizes(*table_toolbar_size_);
        table_toolbar_size_->input()->when(FL_WHEN_ENTER_KEY_ALWAYS);
        table_toolbar_size_->callback([](Fl_Widget* widget,void* context) {
            auto& app=*static_cast<Application*>(context);if(!app.table_toolbar_target()) return;
            app.font_size_->value(static_cast<Fl_Input_Choice*>(widget)->value());app.table_toolbar_->hide();app.choose_size();
        },this);
        auto button=[&](int x,int y,const char* label,Command command,const char* svg,int width=28) {
            auto* control=new Fl_Css_Widget<fltk_toolbar::SvgButton>(presentation_.stylesheet(),x,y,width,28);
            control->css_classes({"ribbon"});if(svg) {control->svg(typelior::icons::themed(svg,dark_),18);icons_.push_back({control,svg,18});} else control->copy_label(label);control->copy_tooltip(presentation_.tr(label).c_str());tooltip_ids_.push_back({control,label});
            table_toolbar_commands_.push_back({control,command});
            control->callback([](Fl_Widget* widget,void* context) {
                auto& app=*static_cast<Application*>(context);if(!app.table_toolbar_target()) return;
                for(const auto& [button,command]:app.table_toolbar_commands_) if(button==widget) {app.table_toolbar_->hide();app.execute(command);return;}
            },this);return control;
        };
        button(276,7,"A+",larger,nullptr);
        button(306,7,"A-",smaller,nullptr);
        button(418,7,"Table properties",table_properties,typelior::icons::layout_properties,40);
        button(8,42,"Bold",bold,typelior::icons::bold);
        button(38,42,"Italic",italic,typelior::icons::italic);
        button(68,42,"Underline",underline,typelior::icons::underline);
        button(104,42,"Borders and shading",table_appearance,typelior::icons::table_borders);
        auto color=[&](int x,bool highlight) {
            auto* control=new fltk_colorchooser::Button(x,42,60,28);control->kind(highlight ? fltk_colorchooser::Kind::highlight : fltk_colorchooser::Kind::text);
            control->copy_label(highlight ? "A*" : "A");control->copy_tooltip(presentation_.tr(highlight ? "Highlight" : "Text color").c_str());
            control->translator([this](auto id) {return presentation_.tr(id);});
            return control;
        };
        // Separate native callbacks retain the palette kind without a second UI model.
        auto* ink=color(140,false);table_toolbar_ink_=ink;ink->callback([](Fl_Widget* widget,void* context) {auto& app=*static_cast<Application*>(context);if(!app.table_toolbar_target()) return;app.table_toolbar_->hide();app.apply_color(false,static_cast<fltk_colorchooser::Button*>(widget)->selected_color());},this);
        auto* highlight=color(204,true);table_toolbar_highlight_=highlight;highlight->callback([](Fl_Widget* widget,void* context) {auto& app=*static_cast<Application*>(context);if(!app.table_toolbar_target()) return;app.table_toolbar_->hide();app.apply_color(true,static_cast<fltk_colorchooser::Button*>(widget)->selected_color());},this);
        auto menu=[&](int x,const char* label,bool insert) {
            auto* control=new Fl_Menu_Button(x,42,90,28);control->copy_label(presentation_.tr(label).c_str());label_ids_.push_back({control,label});
            if(insert) {
                for(auto [caption,command]:{std::pair{"Row above",row_above},{"Row below",row_below},{"Column left",column_left},{"Column right",column_right}})
                    {const auto at=control->add(presentation_.tr(caption).c_str());const_cast<Fl_Menu_Item*>(control->menu())[at].argument(command);}
            } else {
                for(auto [caption,command]:{std::pair{"Row",row_remove},{"Column",column_remove},{"Whole table",table_remove}})
                    {const auto at=control->add(presentation_.tr(caption).c_str());const_cast<Fl_Menu_Item*>(control->menu())[at].argument(command);}
            }
            control->callback([](Fl_Widget* widget,void* context) {
                auto& app=*static_cast<Application*>(context);if(!app.table_toolbar_target()) return;
                const auto* item=static_cast<Fl_Menu_Button*>(widget)->mvalue();if(!item) return;
                const auto command=static_cast<Command>(item->argument());app.table_toolbar_->hide();app.execute(command);
            },this);
        };
        menu(276,"Insert",true);menu(370,"Delete",false);
        table_toolbar_->end();Fl_Group::current(current);
    }
    table_toolbar_source_=std::make_unique<Fl_Widget_Tracker>(&source);table_toolbar_revision_=context.state->revision;table_toolbar_selection_=context.selection;
    typelior::configure_font_chooser(*table_toolbar_font_,presentation_);
    table_toolbar_font_->value(font_choice_->value());table_toolbar_size_->value(font_size_->value());
    for(int i=0;i<table_toolbar_->children();++i) if(source.editable()) table_toolbar_->child(i)->activate();else table_toolbar_->child(i)->deactivate();
    for(int i=0;i<table_toolbar_->children();++i) if(auto* menu=dynamic_cast<Fl_Menu_Button*>(table_toolbar_->child(i));menu && menu->menu()) {
        const bool insert=menu->menu()[0].argument()==row_above;
        const char* captions[]{insert ? "Row above" : "Row",insert ? "Row below" : "Column",insert ? "Column left" : "Whole table","Column right"};
        for(int item=0;item<(insert ? 4 : 3);++item) menu->replace(item,presentation_.tr(captions[item]).c_str());
    }
    const auto values=format_values();
    table_toolbar_ink_->selected_color(values.color.value_or(automatic_color));
    table_toolbar_highlight_->selected_color(values.highlight.value_or(automatic_color));
    for(const auto& [widget,command]:table_toolbar_commands_) if(auto* button=dynamic_cast<Fl_Button*>(widget)) {
        if(command==bold || command==italic || command==underline) {
            button->type(FL_TOGGLE_BUTTON);button->value(command==bold ? values.bold.value_or(false) : command==italic ? values.italic.value_or(false) : values.underline.value_or(TextLine::none)!=TextLine::none);
        }
    }
    presentation_.apply(*table_toolbar_,dark_);
    const auto* owner=source.window();
    table_toolbar_->popup(*source.window(),owner->x_root()+context.x,owner->y_root()+context.y-table_toolbar_->h()-10);
}
#endif
