// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_pane.h"
#include "style_preview.h"
#include "presentation.h"
#include <fltk_cell.h>
#include <FL/Fl.H>
#include <FL/Fl_Table.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Window.H>
#include <algorithm>
#include <array>
namespace typelior {
struct StylePane::Data {
    struct Row {
        StyleEntry entry;
        std::unique_ptr<StylePreview> preview;
        int width=0, height=0;
        float density=0;
    };
    struct List : Fl_Table {
        Data& owner;
        int hover=-1, focused=0, pressed=-1, pressed_column=-1;
        bool menu_press=false;
        explicit List(Data& data) : Fl_Table(4,4,312,374),owner(data) {
            box(FL_NO_BOX); rows(0); cols(3); row_header(0); col_header(0);
            row_resize(0); col_resize(0); end();
        }
        void draw_cell(TableContext,int,int,int,int,int,int) override;
        int handle(int) override;
        void mark(int row) { if (row>=0 && row<rows()) redraw_range(row,row,0,2); }
    };
    StylePane& owner;
    Presentation& text;
    Dispatch dispatch;
    Fl_Group* root;
    List* list;
    Fl_Check_Button* show_preview;
    Fl_Menu_Button* options;
    Fl_Button *create,*clear;
    std::vector<StyleEntry> entries;
    std::vector<Row> rows;
    std::string selected;
    bool dark=false, used_only=false, alphabetical=false;
    fltk_cell::TableCellTextDrawer text_drawer;
    fltk_cell::TableCellImageDrawer image_drawer;
    fltk_cell::TableCellMenuDrawer menu_drawer;
    Data(StylePane&,Presentation&,Dispatch);
    void fill(Fl_Menu_Button&,const StyleEntry&);
    void rebuild();
};

// FLTK owns one table and footer controls; no native widget is allocated per row.
StylePane::Data::Data(StylePane& pane,Presentation& presentation,Dispatch action)
    : owner(pane),text(presentation),dispatch(std::move(action)) {
    auto* previous=Fl_Group::current(); Fl_Group::current(nullptr);
    root=new Fl_Group(0,0,320,460);
    list=new List(*this);
    show_preview=new Fl_Check_Button(8,386,300,26);
    create=new Fl_Button(8,422,92,28); clear=new Fl_Button(108,422,100,28);
    options=new Fl_Menu_Button(216,422,96,28);
    options->add("Styles in use only",0,nullptr,nullptr,FL_MENU_TOGGLE);
    options->add("Sort alphabetically",0,nullptr,nullptr,FL_MENU_TOGGLE);
    options->callback([](Fl_Widget*,void* p) {
        auto& self=*static_cast<Data*>(p);
        self.used_only=self.options->menu()[0].value(); self.alphabetical=self.options->menu()[1].value(); self.rebuild();
    },this);
    show_preview->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->rebuild(); },this);
    create->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->dispatch(StyleCommand::create,{}); },this);
    clear->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->dispatch(StyleCommand::clear,{}); },this);
    root->resizable(nullptr); root->end(); Fl_Group::current(previous);
}

// Fl_Table alone supplies row/column coordinates and scroll hit testing. Drawers
// share the exact same rectangles; only visible rows retain synthetic font images.
void StylePane::Data::List::draw_cell(TableContext context,int row,int column,int x,int y,int width,int height) {
    auto& d=owner;
    if (context==CONTEXT_STARTPAGE) {
        int first,last,left,right; visible_cells(first,last,left,right);
        for (int i=0;i<static_cast<int>(d.rows.size());++i) if(i<first || i>last) d.rows[i].preview.reset();
        return;
    }
    if (context!=CONTEXT_CELL || row<0 || row>=static_cast<int>(d.rows.size())) return;
    auto& value=d.rows[row];
    const bool active=value.entry.definition.key==d.selected;
    fltk_cell::CellStyle style;
    style.background=color(); style.foreground=labelcolor(); style.grid=false; style.padding=4;
    style.selected_background=fl_color_average(FL_SELECTION_COLOR,color(),active ? .20f : .10f);
    style.selected_foreground=labelcolor(); style.focus=FL_SELECTION_COLOR; style.font_size=13;
    const fltk_cell::CellState state{active || row==hover,active || (Fl::focus()==this && row==focused),true};
    fltk_cell::CellValue content;
    if (column==0) {
        content=d.text.style_caption(value.entry.definition.key,value.entry.definition.name);
        if (d.show_preview->value()) {
            const float density=Fl::screen_scale(window() ? window()->screen_num() : 0);
            if (!value.preview || value.width!=width || value.height!=height || value.density!=density) {
                value.preview=std::make_unique<StylePreview>(false);
                value.width=width; value.height=height; value.density=density;
                try { value.preview->update(value.entry.resolved,std::max(1,width-8),std::max(1,height-8),density,d.text.style_caption(value.entry.definition.key,value.entry.definition.name)); }
                catch (...) { value.preview.reset(); }
            }
            if (value.preview && value.preview->image()) {
                content=value.preview->image(); d.image_drawer.draw({{x,y,width,height},content,style,state}); return;
            }
        }
        d.text_drawer.alignment=FL_ALIGN_LEFT;
        d.text_drawer.draw({{x,y,width,height},content,style,state});
    } else if (column==1) {
        content=std::string("\xC2\xB6"); d.text_drawer.alignment=FL_ALIGN_CENTER;
        d.text_drawer.draw({{x,y,width,height},content,style,state});
    } else d.menu_drawer.draw({{x,y,width,height},content,style,state});
}

// A complete press/release uses one native table hit, never stale child bounds.
// Hover invalidates only old/new rows; keyboard movement does not apply a style.
int StylePane::Data::List::handle(int event) {
    int row=-1,column=-1; ResizeFlag resize;
    const auto context=cursor2rowcol(row,column,resize);
    const bool cell=context==CONTEXT_CELL && row>=0 && row<rows();
    if(event==FL_MOVE || event==FL_ENTER || event==FL_LEAVE) {
        const int next=event!=FL_LEAVE && cell ? row : -1;
        if(next!=hover) { mark(hover); hover=next; mark(hover); }
    }
    if(event==FL_PUSH && cell) {
        focused=row; take_focus(); mark(row);
        if(Fl::event_button()==FL_RIGHT_MOUSE || column==2) {
            menu_press=true; pressed=-1;
            owner.owner.menu(*this,owner.rows[row].entry.definition.key); return 1;
        }
        if(Fl::event_button()==FL_LEFT_MOUSE) { menu_press=false; pressed=row; pressed_column=column; return 1; }
    }
    if(event==FL_DRAG && (pressed>=0 || menu_press)) return 1;
    if(event==FL_RELEASE && (pressed>=0 || menu_press)) {
        const bool apply=!menu_press && cell && pressed==row && pressed_column==column;
        pressed=-1; menu_press=false;
        if(apply) owner.dispatch(StyleCommand::apply,owner.rows[row].entry.definition.key);
        return 1;
    }
    if(event==FL_KEYDOWN && rows()) {
        focused=std::clamp(focused,0,rows()-1);
        const auto key=Fl::event_key();
        if(key==FL_Menu || (key==FL_F+10 && Fl::event_state(FL_SHIFT))) {
            owner.owner.menu(*this,owner.rows[focused].entry.definition.key); return 1;
        }
        if(key==FL_Enter || key==' ') { owner.dispatch(StyleCommand::apply,owner.rows[focused].entry.definition.key); return 1; }
        if(key==FL_Up || key==FL_Down) {
            mark(focused); focused=std::clamp(focused+(key==FL_Down ? 1 : -1),0,rows()-1);
            int first,last,left,right; visible_cells(first,last,left,right);
            if(focused<first || focused>last) row_position(focused);
            mark(focused); return 1;
        }
    }
    return Fl_Table::handle(event);
}

void StylePane::Data::fill(Fl_Menu_Button& menu,const StyleEntry& entry) {
    menu.clear(); menu.color(root->color()); menu.textcolor(root->labelcolor());
    auto add = [&](const std::string& label,StyleCommand action,int flags = 0) {
        const auto index = menu.add(label.c_str(),0,nullptr,nullptr,flags);
        const_cast<Fl_Menu_Item*>(menu.menu())[index].argument(static_cast<long>(action));
    };
    add(text.tr("Apply"),StyleCommand::apply);
    add(text.tr("Update style from current formatting"),StyleCommand::update);
    add(text.tr("Modify..."),StyleCommand::modify);
    add(text.tr("Rename..."),StyleCommand::rename,FL_MENU_DIVIDER);
    add(text.tr("Select next use")+" ("+std::to_string(entry.uses)+")",StyleCommand::next_use,entry.uses ? 0 : FL_MENU_INACTIVE);
    add(text.tr(entry.gallery ? "Remove from style gallery" : "Add to style gallery"),StyleCommand::gallery,FL_MENU_DIVIDER);
    add(text.tr("Delete style"),StyleCommand::remove,entry.removable ? 0 : FL_MENU_INACTIVE);
}


// Keep identities/metadata, not widgets. Table row heights and native scrollbars
// remain the only geometry authority, including after floating and DPI changes.
void StylePane::Data::rebuild() {
    rows.clear();
    auto values=entries;
    if(alphabetical) std::stable_sort(values.begin(),values.end(),[](const auto& a,const auto& b) { return a.definition.name<b.definition.name; });
    for(auto& entry:values) if(!used_only || entry.uses) { Row row; row.entry=std::move(entry); rows.push_back(std::move(row)); }
    list->hover=-1; list->pressed=-1; list->menu_press=false;
    list->rows(static_cast<int>(rows.size())); list->row_height_all(show_preview->value() ? 46 : 28);
    list->row_position(0); list->redraw(); owner.layout();
}
StylePane::StylePane(Presentation& text,Dispatch dispatch) : data_(std::make_unique<Data>(*this,text,std::move(dispatch))) { retranslate(); }
StylePane::~StylePane() {
    data_->rows.clear();
    for(auto* control:std::array<Fl_Widget*,4>{data_->show_preview,data_->options,data_->create,data_->clear}) control->callback(Fl_Widget::default_callback);
}
Fl_Group& StylePane::widget() { return *data_->root; }

// Native menus may retain references; defer rebuilding until the host can retry.
bool StylePane::refresh(std::vector<StyleEntry> entries,std::string selected,bool dark) {
    if(Fl::grab() || Fl::modal()) return false;
    auto& d=*data_;
    const bool changed=d.entries!=entries;
    if(d.selected!=selected) { d.selected=std::move(selected); d.list->redraw(); }
    if(d.dark!=dark) { d.dark=dark; d.text.apply(*d.root,dark); }
    if(changed) { d.entries=std::move(entries); d.rebuild(); }
    layout(); return true;
}

// Explicit footer layout prevents root-group resizing from stretching controls.
// Bounds change only after actual size/move changes, never during idle refresh.
void StylePane::layout() {
    auto& d=*data_; const int x=d.root->x(),y=d.root->y(),w=d.root->w(),h=d.root->h();
    // Fl_Table repaints individual cells after child damage; a filled box applied
    // by generic CSS would clear the other cells before that partial paint.
    d.list->box(FL_NO_BOX);
    d.root->color(FL_BACKGROUND_COLOR); d.root->labelcolor(FL_FOREGROUND_COLOR);
    d.list->color(FL_BACKGROUND_COLOR); d.list->labelcolor(FL_FOREGROUND_COLOR);
    for(int i=0;i<d.list->children();++i)
        if(auto* scroll=dynamic_cast<Fl_Scroll*>(d.list->child(i))) scroll->box(FL_NO_BOX);
    auto place=[](Fl_Widget& widget,int x,int y,int width,int height) {
        if(widget.x()==x && widget.y()==y && widget.w()==width && widget.h()==height) return;
        widget.resize(x,y,std::max(1,width),std::max(1,height)); widget.redraw();
    };
    // At the generic dock's smallest floating sizes, prioritize usable cells;
    // footer controls return when space permits instead of covering the list.
    const bool buttons=w>=260 && h>=112, preview=h>=64;
    auto visible=[&](Fl_Widget& control,bool value) {
        if(bool(control.visible())==value) return;
        if(value) control.show(); else control.hide();
        d.root->redraw();
    };
    visible(*d.show_preview,preview);
    for(auto* control : {static_cast<Fl_Widget*>(d.create),static_cast<Fl_Widget*>(d.clear),static_cast<Fl_Widget*>(d.options)}) visible(*control,buttons);
    const int footer=buttons ? 86 : preview ? 36 : 8;
    place(*d.list,x+4,y+4,w-8,std::max(1,h-footer));
    const int available=std::max(60,w-8-Fl::scrollbar_size());
    const std::array<int,3> widths{std::max(16,available-46),20,26};
    for(int col=0;col<3;++col) if(d.list->col_width(col)!=widths[col]) d.list->col_width(col,widths[col]);
    place(*d.show_preview,x+8,y+std::max(4,h-(buttons ? 74 : 30)),w-16,26);
    const int button=std::max(1,(w-32)/3);
    place(*d.create,x+8,y+std::max(32,h-38),button,28);
    place(*d.clear,x+16+button,y+std::max(32,h-38),button,28);
    place(*d.options,x+24+2*button,y+std::max(32,h-38),button,28);
}
bool StylePane::menu(Fl_Widget& anchor,std::string key) {
    // Both ribbon context gestures and row arrows use native menu action values;
    // copy the selected command before destroying the temporary native menu.
    auto& d = *data_;
    const auto found = std::find_if(d.entries.begin(),d.entries.end(),[&](const auto& entry) { return entry.definition.key == key; });
    if (found == d.entries.end()) return false;
    Fl_Widget_Tracker alive(&anchor);
    auto* previous = Fl_Group::current(); Fl_Group::current(nullptr);
    Fl_Menu_Button menu(0,0,1,1); menu.type(Fl_Menu_Button::POPUP3); menu.box(FL_NO_BOX); Fl_Group::current(previous);
    d.fill(menu,*found);
    const auto* chosen = menu.popup();
    if (!chosen || alive.deleted()) return false;
    const auto action = static_cast<StyleCommand>(chosen->argument());
    d.dispatch(action,std::move(key)); return true;
}

void StylePane::previews(bool enabled) { data_->show_preview->value(enabled); data_->rebuild(); }
bool StylePane::previews() const { return bool(data_->show_preview->value()); }
void StylePane::retranslate() {
    auto& d=*data_;
    d.show_preview->copy_label(d.text.tr("Show preview").c_str()); d.create->copy_label(d.text.tr("New style...").c_str());
    d.clear->copy_label(d.text.tr("Clear formatting").c_str()); d.options->copy_label(d.text.tr("Options").c_str());
    d.options->replace(0,d.text.tr("Styles in use only").c_str()); d.options->replace(1,d.text.tr("Sort alphabetically").c_str());
    d.rebuild();
}
}
