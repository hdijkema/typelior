// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_pane.h"
#include "style_preview.h"
#include "presentation.h"
#include <fltk_ribbon/ribbon.h>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Window.H>
#include <algorithm>
#include <array>

namespace typelior {
struct StylePane::Data {
    struct Row {
        Data& owner;
        StyleEntry entry;
        fltk_ribbon::GalleryItem* button = nullptr;
        Fl_Menu_Button* dropdown = nullptr;
        Fl_Box* kind = nullptr;
        std::unique_ptr<StylePreview> preview;
        int preview_width = 0;
        float preview_dpi = 0;
        Row(Data& host,StyleEntry value) : owner(host),entry(std::move(value)) {}
        ~Row() {
            preview.reset();
            if (button) { button->context_menu({}); button->callback(Fl_Widget::default_callback); }
            if (dropdown) dropdown->callback(Fl_Widget::default_callback);
        }
    };
    StylePane& owner;
    Presentation& text;
    Dispatch dispatch;
    Fl_Group* root;
    Fl_Scroll* scroll;
    Fl_Check_Button* show_preview;
    Fl_Menu_Button* options;
    Fl_Button *create, *clear;
    Fl_Callback* native_scroll;
    void* native_scroll_data;
    std::vector<StyleEntry> entries;
    std::vector<std::unique_ptr<Row>> rows;
    std::string selected;
    bool dark = false, used_only = false, alphabetical = false;
    Data(StylePane& pane,Presentation& presentation,Dispatch action);
    void fill(Fl_Menu_Button& menu,const StyleEntry& entry);
    void rebuild();
    void update_row(Row& row);
};

// Parent ownership stays with the dock host. Construction restores the caller's
// current FLTK group; all callbacks borrow this controller's bounded lifetime.
StylePane::Data::Data(StylePane& pane,Presentation& presentation,Dispatch action)
    : owner(pane),text(presentation),dispatch(std::move(action)) {
    auto* previous = Fl_Group::current(); Fl_Group::current(nullptr);
    root = new Fl_Group(0,0,320,460);
    scroll = new Fl_Scroll(4,4,312,374); scroll->type(Fl_Scroll::VERTICAL); scroll->end();
    show_preview = new Fl_Check_Button(8,386,300,26); show_preview->copy_label(text.tr("Show preview").c_str());
    show_preview->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->rebuild(); },this);
    create = new Fl_Button(8,422,92,28); create->copy_label(text.tr("New style...").c_str());
    create->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->dispatch(StyleCommand::create,{}); },this);
    clear = new Fl_Button(108,422,100,28); clear->copy_label(text.tr("Clear formatting").c_str());
    clear->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->dispatch(StyleCommand::clear,{}); },this);
    options = new Fl_Menu_Button(216,422,96,28); options->copy_label(text.tr("Options").c_str());
    options->add(text.tr("Styles in use only").c_str(),0,nullptr,nullptr,FL_MENU_TOGGLE);
    options->add(text.tr("Sort alphabetically").c_str(),0,nullptr,nullptr,FL_MENU_TOGGLE);
    options->callback([](Fl_Widget*,void* p) {
        auto& self = *static_cast<Data*>(p);
        self.used_only = self.options->menu()[0].value(); self.alphabetical = self.options->menu()[1].value(); self.rebuild();
    },this);
    root->resizable(scroll); root->end(); Fl_Group::current(previous);
    native_scroll = scroll->scrollbar.callback(); native_scroll_data = scroll->scrollbar.user_data();
    scroll->scrollbar.callback([](Fl_Widget* widget,void* p) {
        auto& self = *static_cast<Data*>(p); self.native_scroll(widget,self.native_scroll_data); self.owner.layout();
    },this);
}

// Every entry is a real action supported by the current paragraph-style model.
// Disjoint multi-selection and character/linked-style commands are not simulated.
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

// Rebuild only for changed row identity/filter/order. Preview masks are created
// lazily for visible rows and released as they scroll offscreen.
void StylePane::Data::rebuild() {
    rows.clear(); scroll->clear(); scroll->scroll_to(0,0);
    auto values = entries;
    if (alphabetical) std::stable_sort(values.begin(),values.end(),[](const auto& a,const auto& b) { return a.definition.name < b.definition.name; });
    for (auto& entry : values) {
        if (used_only && !entry.uses) continue;
        auto row = std::make_unique<Row>(*this,entry);
        auto* binding = row.get(); scroll->begin();
        row->button = new fltk_ribbon::GalleryItem(4,4,240,28,entry.definition.name.c_str()); row->button->list_row(true);
        row->button->preview("",FL_HELVETICA,13);
        row->button->callback([](Fl_Widget*,void* p) { auto& row = *static_cast<Row*>(p); row.owner.dispatch(StyleCommand::apply,row.entry.definition.key); },binding);
        row->button->context_menu([binding](fltk_ribbon::GalleryItem& anchor) { return binding->owner.owner.menu(anchor,binding->entry.definition.key); });
        row->kind = new Fl_Box(250,4,18,28,"\xC2\xB6");
        row->kind->copy_tooltip(text.tr("Paragraph style").c_str());
        row->dropdown = new Fl_Menu_Button(272,4,24,28);
        row->dropdown->copy_tooltip(text.tr("Style actions").c_str());
        fill(*row->dropdown,entry);
        row->dropdown->callback([](Fl_Widget* widget,void* p) {
            auto& row = *static_cast<Row*>(p); auto& menu = *static_cast<Fl_Menu_Button*>(widget);
            if (const auto* item = menu.mvalue()) row.owner.dispatch(static_cast<StyleCommand>(item->argument()),row.entry.definition.key);
        },binding);
        scroll->end(); rows.push_back(std::move(row));
    }
    text.apply(*root,dark);
    owner.layout();
}

// Preserve a selected row independently of keyboard focus. A preview is an owned
// synthetic raster and never expands the document's font resource generation.
void StylePane::Data::update_row(Row& row) {
    const bool active = row.entry.definition.key == selected;
    if (bool(row.button->value()) != active) { row.button->value(active); row.button->redraw(); }
    const auto background = show_preview->value() ? FL_WHITE : root->color();
    if (row.button->color() != background) { row.button->color(background); row.button->redraw(); }
    const bool visible = root->visible_r() && row.button->y()+row.button->h() > scroll->y() && row.button->y() < scroll->y()+scroll->h();
    if (!show_preview->value() || !visible) { row.preview.reset(); return; }
    const auto dpi = row.button->window() ? Fl::screen_scale(row.button->window()->screen_num()) : 1.f;
    if (!row.preview || row.preview_width != row.button->w() || row.preview_dpi != dpi) {
        row.preview = std::make_unique<StylePreview>(*row.button,false);
        row.preview_width = row.button->w(); row.preview_dpi = dpi;
        try { row.preview->update(row.entry.resolved,text.tr(row.entry.definition.name)); }
        catch (...) { row.preview.reset(); }
    }
}

StylePane::StylePane(Presentation& text,Dispatch dispatch) : data_(std::make_unique<Data>(*this,text,std::move(dispatch))) {}
StylePane::~StylePane() {
    data_->rows.clear();
    data_->scroll->scrollbar.callback(data_->native_scroll,data_->native_scroll_data);
    for (auto* control : std::array<Fl_Widget*,4>{data_->show_preview,data_->options,data_->create,data_->clear}) control->callback(Fl_Widget::default_callback);
}
Fl_Group& StylePane::widget() { return *data_->root; }

// A modal native menu may retain pointers into a row. Defer metadata/widget
// changes until the caller can retry with a fresh current document snapshot.
bool StylePane::refresh(std::vector<StyleEntry> entries,std::string selected,bool dark) {
    if (Fl::grab() || Fl::modal()) return false;
    auto& d = *data_;
    const bool theme_changed = d.dark != dark;
    const bool changed = d.entries != entries || theme_changed;
    d.selected = std::move(selected); d.dark = dark;
    if (changed) {
        const bool same_rows = d.entries.size() == entries.size() && std::equal(d.entries.begin(),d.entries.end(),entries.begin(),[](const auto& a,const auto& b) {
            return a.definition.key == b.definition.key && a.definition.name == b.definition.name && a.resolved == b.resolved;
        });
        d.entries = std::move(entries);
        if (!same_rows || d.rows.empty() || d.alphabetical || d.used_only) d.rebuild();
        else {
          if (theme_changed) d.text.apply(*d.root,dark);
          for (auto& row : d.rows) {
            for (const auto& value : d.entries) if (value.definition.key == row->entry.definition.key) row->entry = value;
            d.fill(*row->dropdown,row->entry);
          }
        }
    }
    layout(); return true;
}

// Called synchronously by the generic dock resize hook and native scrollbar.
// No full document/layout refresh is requested by pane geometry changes.
void StylePane::layout() {
    auto& d = *data_; const int height = d.show_preview->value() ? 46 : 28;
    int top = d.scroll->y()+4-d.scroll->yposition();
    const int width = std::max(80,d.scroll->w()-Fl::scrollbar_size()-8);
    for (auto& row : d.rows) {
        row->button->resize(d.scroll->x()+4,top,std::max(30,width-46),height);
        row->kind->resize(d.scroll->x()+width-40,top,18,height);
        row->dropdown->resize(d.scroll->x()+width-20,top,24,height);
        d.update_row(*row); top += height+2;
    }
    d.root->init_sizes();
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
    auto& d = *data_;
    d.show_preview->copy_label(d.text.tr("Show preview").c_str()); d.create->copy_label(d.text.tr("New style...").c_str());
    d.clear->copy_label(d.text.tr("Clear formatting").c_str()); d.options->copy_label(d.text.tr("Options").c_str());
    d.options->replace(0,d.text.tr("Styles in use only").c_str()); d.options->replace(1,d.text.tr("Sort alphabetically").c_str());
    d.rebuild();
}
}
