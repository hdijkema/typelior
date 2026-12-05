// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "property_dialog.h"
#include <fltk_utils/size_grid.h>
#include <fltk_utils/optional_number.h>
#include <fltk_ribbon/ribbon.h>
#include <FL/Fl_Box.H>
#include <cmath>
#include <stdexcept>
using namespace turjan;
// Reuse a library-owned native menu and the standard ribbon split composition.
// Translation/theme are host callbacks; the utility never sees the document.
void Application::create_table_picker(Fl_Button& action,fltk_ribbon::Group& group) {
    auto* menu=new Fl_Css_Widget<fltk_utils::SizeMenu>(presentation_.stylesheet(),0,0,1,1);
    menu->css_classes({"ribbon"}); menu->tooltip("Choose table size"); table_size_menu_=menu;
    menu->more_caption("Insert table...");
    menu->format([this](fltk_utils::GridSize size) { return size.columns ? presentation_.tr("Table")+" "+std::to_string(size.columns)+" × "+std::to_string(size.rows) : presentation_.tr("Insert table"); });
    menu->theme([this](Fl_Window& popup) { table_picker_revision_=document_->snapshot()->revision; presentation_.apply(popup,dark_); });
    menu->callback([](Fl_Widget* widget,void* context) {
        auto& app=*static_cast<Application*>(context); auto& picker=*static_cast<fltk_utils::SizeMenu*>(widget);
        try {
            if(app.document_->snapshot()->revision!=app.table_picker_revision_) throw std::runtime_error("The document changed while choosing a table size. Please try again.");
            if(picker.more()) app.table_dimensions_dialog();
            else { const auto size=picker.selected_size(); app.insert_table(size.rows,size.columns); }
        } catch(const std::exception& error) { app.report_error(error); }
    },this);
    auto* split=new fltk_ribbon::SplitButton(action,*menu); group.add_column(72).add_control(*split,3);
    command_buttons_.push_back({menu,table_picker});
}
void Application::open_table_picker() { if(table_size_menu_) table_size_menu_->open(); }
// Validate a private candidate before one canonical insertion. Invalid dimensions
// remain editable, Cancel is a no-op, and stale documents do not receive a draft.
void Application::table_dimensions_dialog() {
    if(!active_->editable()) return;
    const auto state=document_->snapshot();
    using namespace typelior::property_ui; Dialog form(390,230,"Insert table",presentation_);
    auto* columns=new fltk_utils::OptionalNumber(165,30,185,26); columns->copy_label(presentation_.tr("Columns").c_str()); columns->copy_tooltip(presentation_.tr("Columns").c_str());
    auto* rows=new fltk_utils::OptionalNumber(165,72,185,26); rows->copy_label(presentation_.tr("Rows").c_str()); rows->copy_tooltip(presentation_.tr("Rows").c_str());
    for(auto* field:{columns,rows}) { field->range(1,64); field->precision(0); field->step(1); field->value(2); }
    auto* note=new Fl_Box(24,118,342,52); note->copy_label(presentation_.tr("1 to 64 rows and columns. Columns must fit the available page or cell width.").c_str()); note->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    form.show(presentation_,dark_);
    while(form.accepted()) try {
        if(document_->snapshot()!=state) throw std::runtime_error("The document changed while choosing a table size. Please try again.");
        const auto r=rows->value(),c=columns->value();
        if(!r || !c || *r<1 || *c<1 || *r>64 || *c>64 || std::floor(*r)!=*r || std::floor(*c)!=*c) throw std::invalid_argument("Enter 1 to 64 whole rows and columns.");
        insert_table(static_cast<std::size_t>(*r),static_cast<std::size_t>(*c)); return;
    } catch(const std::exception& error) { form.error(error,presentation_); }
}
#endif
