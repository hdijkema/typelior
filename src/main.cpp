// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/view.h>
#include "recovery.h"
#include "presentation.h"
#include "formatting.h"
#include "style_dialog.h"
#include "style_properties.h"
#include "style_pane.h"
#include <fltk_dock.h>
#include <fltk_utils/window_state.h>
#include <FL/Fl_Preferences.H>
#include <unordered_map>
#include <fltk_colorchooser/color_chooser.h>
#include <cstdlib>
#include <filesystem>
#ifdef TYPELIOR_PAGED_PREVIEW
#include <fltk_writer/paged_view.h>
#include <turjan/render.h>
#include "fonts.h"
#include "font_catalog.h"
#endif
#include "font_chooser.h"
#include <fltk_fontchooser/font_chooser.h>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <array>
#include <charconv>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Double_Window.H>
#include <fltk_toolbar_svg.h>
#include <fltk_css_widgets.h>
#include <fltk_tristate_check_button.h>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Menu_Button.H>
#include <fltk_ribbon/ribbon.h>
#include "ribbon_icons.h"
#include <FL/Fl_Menu_Bar.H>
#include <FL/fl_ask.H>
#include <FL/fl_utf8.h>
#ifdef TYPELIOR_TEST_CAPTURE
#include "../tests/ui/native_events.h"
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#endif
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <sstream>

#if defined(TYPELIOR_TEST_CAPTURE) && defined(TYPELIOR_PAGED_PREVIEW) && defined(_WIN32)
namespace typelior { int system_font_probe(const std::filesystem::path& output); }
#endif

using namespace fltk_writer;

// Test input stays explicit across native popup loops; ordinary builds retain
// FLTK dispatch and do not install the optional test boundary.
static int smoke_event(int event,Fl_Window* window) {
#ifdef TYPELIOR_TEST_CAPTURE
    return typelior_test::NativeEvents::send(event,window);
#else
    return Fl::handle(event,window);
#endif
}

// Find semantic native controls inside tab/group compositions; decorative captions
// and the tab page itself are not editable fields.
static Fl_Widget* font_control(Fl_Group& group,const char* name) {
    for (int i = 0; i < group.children(); ++i) {
        auto* child = group.child(i);
        if (child->tooltip() && std::string_view(child->tooltip()) == name) return child;
        if (!dynamic_cast<Fl_Box*>(child) && !child->as_group() && child->label() && std::string_view(child->label()) == name) return child;
        if (auto* nested = child->as_group()) if (auto* found = font_control(*nested,name)) return found;
    }
    return nullptr;
}
// FLTK environment values and argv are UTF-8; preserve them as Windows Unicode paths.
std::filesystem::path utf8_path(const char* value) {
    const std::string_view text(value);
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

#ifdef TYPELIOR_PAGED_PREVIEW
// Reuse ordinary modal FLTK controls. Only validated dimensions leave the dialog;
// cancellation changes neither document nor selection, and labels are owned copies.
static std::optional<std::pair<std::size_t, std::size_t>> table_dimensions(typelior::Presentation& presentation, bool dark) {
    Fl_Double_Window dialog(370, 180);
    dialog.copy_label(presentation.tr("Insert table").c_str());
    auto* rows = new Fl_Int_Input(120, 25, 215, 28);
    rows->copy_label(presentation.tr("Rows").c_str()); rows->value("2");
    auto* columns = new Fl_Int_Input(120, 65, 215, 28);
    columns->copy_label(presentation.tr("Columns").c_str()); columns->value("2");
    auto* insert = new Fl_Return_Button(145, 125, 90, 30);
    insert->copy_label(presentation.tr("Insert").c_str());
    auto* cancel = new Fl_Button(245, 125, 90, 30);
    cancel->copy_label(presentation.tr("Cancel").c_str()); cancel->shortcut(FL_Escape);
    int action = 0;
    insert->callback([](Fl_Widget*, void* p) { *static_cast<int*>(p) = 1; }, &action);
    cancel->callback([](Fl_Widget*, void* p) { *static_cast<int*>(p) = 2; }, &action);
    dialog.callback([](Fl_Widget*, void* p) { *static_cast<int*>(p) = 2; }, &action);
    dialog.end(); dialog.set_modal(); presentation.apply(dialog, dark); dialog.show();
    auto number = [](const char* text) -> std::optional<std::size_t> {
        const std::string_view value(text);
        std::size_t result = 0;
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || !result || result > 16) return {};
        return result;
    };
    for (;;) {
        while (!action) Fl::wait(.05);
        if (action == 2) return {};
        const auto r = number(rows->value()), c = number(columns->value());
        if (r && c) return std::pair{*r, *c};
        fl_alert("%s", presentation.tr("Enter 1 to 16 rows and columns.").c_str()); action = 0;
    }
}
#endif

// goal: Host writer's public engine/widget APIs in the first Typelior preview.
// pre: Construct/run/destroy on the FLTK owner thread; tests supply isolated storage.
// result: Shared document inspection and commands, with independent view selection.
// internals: Window owns widgets; scoped observer refreshes status after commits.
//            LiveRange is transient selection metadata, never a second text model.
class Application {
public:
    explicit Application(bool smoke, std::filesystem::path recovery_override = {});
    int recovery_test();
    ~Application() {
        Fl::remove_timeout(poll,this); Fl::remove_timeout(style_dispatch,this);
        if (style_dock_) style_dock_->resize_callback({});
    }
    int run(bool smoke, const char* capture);
private:
    enum Command { append, prefix, underline, underline_none, underline_single, underline_double, strike, superscript, subscript, font_ink, font_highlight, clear_font, case_upper, case_lower, case_toggle, bold, italic, larger, smaller, align_left, align_center, align_right, align_justify, indent_less, indent_more, paragraph_settings, undo, redo, copy, cut, paste, all, table_insert, table_remove, row_above, row_below, column_left, column_right, zoom_in, zoom_out, fit_width, new_shared_window, toggle_dark, toggle_ribbon, focus_ribbon };
    static void poll(void* context);
    void theme(bool dark);
    void retranslate();
    void layout_chrome();
    TextRange format_range() const;
    typelior::ParagraphFormat format_values() const;
    void formatting(const typelior::ParagraphFormatPatch& patch);
    void choose_font();
    void choose_size();
    void apply_color(bool highlight,std::uint32_t color);
    void font_dialog();
    void choose_style(typelior::ParagraphPreset preset);
    void paragraph_dialog();
    void manage_styles(std::string key = {},bool create = false);
    void show_styles();
    void refresh_style_pane();
    void queue_style(typelior::StyleCommand command,std::string key);
    void style_action(typelior::StyleCommand command,const std::string& key);
    static void style_dispatch(void* context);
    fltk_ribbon::GalleryItem* gallery_item(const std::string& key) const;
    void sync_font_resources();
    void refresh_style_previews();
#ifdef TYPELIOR_PAGED_PREVIEW
    void new_window();
    void insert_table(std::size_t rows, std::size_t columns);
#endif
    void execute(Command command);
    void selection();
    void status();
    void close();
    void report_error(const std::exception& error);
    static void changed(void* context, const Change&) noexcept;
    std::shared_ptr<Document> document_ = std::make_shared<Document>();
    typelior::Presentation presentation_; // Outlives CSS-aware window children.
    Fl_Double_Window window_{1100, 800, "Typelior | Local document"};
#ifdef TYPELIOR_PAGED_PREVIEW
    std::shared_ptr<LayoutSession> session_;
    Fl_Paged_Writer_View* left_ = nullptr;
    Fl_Paged_Writer_View* active_ = nullptr;
    struct ExtraWindow { std::unique_ptr<Fl_Double_Window> window; Fl_Paged_Writer_View* view; };
    std::vector<ExtraWindow> extra_windows_;
#else
    Fl_Writer_View* left_ = nullptr;
#endif
    std::vector<std::pair<Fl_Widget*, std::string>> label_ids_;
    std::vector<std::pair<Fl_Widget*, std::string>> tooltip_ids_;
    std::vector<std::pair<int, std::string>> menu_ids_;
    Fl_Menu_Bar* menu_ = nullptr;
    bool dark_ = false;
    bool smoke_ = false;
    std::unique_ptr<Fl_Preferences> preferences_;
    bool start_maximized_ = false;
    fltk_ribbon::Ribbon* ribbon_ = nullptr;
    fltk_ribbon::Page* table_page_ = nullptr;
    Fl_Menu_Button* paste_menu_ = nullptr;
    Fl_Font_Chooser* font_choice_ = nullptr;
    Fl_Input_Choice* font_size_ = nullptr;
    fltk_ribbon::Gallery* style_gallery_ = nullptr;
    std::vector<std::pair<fltk_ribbon::GalleryItem*, typelior::ParagraphPreset>> style_buttons_;
    struct ExtraStyle { Application* app; fltk_ribbon::GalleryItem* button; std::string key; bool wanted = true; };
    std::vector<std::unique_ptr<ExtraStyle>> extra_styles_;
    fltk_dock::Host* dock_host_ = nullptr;
    fltk_dock::Panel* style_dock_ = nullptr;
    std::unique_ptr<typelior::StylePane> style_pane_;
    std::vector<typelior::StyleEntry> pane_entries_;
    std::uint64_t pane_revision_ = UINT64_MAX;
    std::vector<std::pair<typelior::StyleCommand,std::string>> style_commands_;
    std::vector<NamedStyle> gallery_definitions_;
    bool gallery_initialized_ = false;
    std::size_t font_generation_ = 0;
    struct Icon { fltk_toolbar::SvgButton* button; const char* markup; int size; bool color = false, highlight = false; };
    std::vector<Icon> icons_;
    std::vector<std::pair<Fl_Widget*, Command>> command_buttons_;
    std::vector<std::pair<Fl_Button*, Alignment>> alignment_buttons_;
    Fl_Button* bold_button_ = nullptr;
    Fl_Button* italic_button_ = nullptr;
    Fl_Button* underline_button_ = nullptr;
    Fl_Button* strike_button_ = nullptr;
    Fl_Button* super_button_ = nullptr;
    Fl_Button* sub_button_ = nullptr;
    Fl_Menu_Button* case_menu_ = nullptr;
    fltk_colorchooser::Button* ink_choice_ = nullptr;
    fltk_colorchooser::Button* highlight_choice_ = nullptr;
    std::uint32_t last_ink_ = 0xc00000, last_highlight_ = 0xffff00;
    std::string command_text_ = "New text ";
    Fl_Box* status_ = nullptr;
    std::optional<LiveRange> range_;
    std::unique_ptr<typelior::RecoveryStore> recovery_;
    std::string recovery_note_;
    std::filesystem::path recovery_path_;
    Connection connection_; // Disconnect before widgets/context are destroyed.
};

// Synthetic content is disposable; app commands always use Document::edit.
Application::Application(bool smoke, std::filesystem::path recovery_override) : smoke_(smoke) {
    std::filesystem::path recovery_path;
    std::int64_t recovery_sequence = 0;
    bool recovered = false;
    if (!smoke || !recovery_override.empty()) {
        const auto* local = fl_getenv("LOCALAPPDATA");
        if (recovery_override.empty()) {
            if (!local || !*local) throw std::runtime_error("LOCALAPPDATA is required for automatic recovery");
            recovery_path = utf8_path(local) / "Typelior" / "recovery" / "document.sqlite";
        } else recovery_path = recovery_override;
        recovery_path_ = recovery_path;
        if (auto checkpoint = typelior::read_recovery(recovery_path)) {
            document_ = std::make_shared<Document>(checkpoint->checkpoint);
            recovery_sequence = checkpoint->head_sequence;
            recovered = true;
            if (checkpoint->rejected_newer) recovery_note_ = "Recovered an older valid checkpoint after detecting damaged newer data.";
        }
    }
    if (!recovered && smoke && recovery_override.empty()) document_->edit("Preview document", [](Edit& edit) {
        edit.insert({1, 0}, "Welcome to Typelior.");
        edit.append_paragraph("Two views, one document. Select paragraphs independently.");
        edit.append_paragraph("Use the text field below to try document commands.");
        edit.append_paragraph("Unicode: caf\xC3\xA9, e\xCC\x81, na\xC3\xAFve, \xCE\xB1\xCE\xB2\xCE\xB3.");
#ifdef TYPELIOR_PAGED_PREVIEW
        for (int i = 0; i < 48; ++i)
            edit.append_paragraph("A native page view uses the same shaped text, line breaks and page geometry as PDF output. Scroll and zoom each view independently; select text by dragging the mouse.");
        const auto last = edit.append_paragraph("An authored page break starts this final section.");
        ParagraphStyle style;
        style.layout.page_break_before = true;
        edit.set_style(last, style);
#endif
    });
    document_->clear_history();
    auto* menu = new Fl_Menu_Bar(0, 0, 1100, 30);
    menu_ = menu;
    menu->add("&File/&Quit", FL_CTRL + 'q', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->close();
    }, this);
    menu->add("&Edit/&Undo", FL_CTRL + 'z', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->execute(undo);
    }, this);
    menu->add("&Edit/&Redo", FL_CTRL + 'y', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->execute(redo);
    }, this);
    menu->add("&Format/&Bold paragraph", FL_CTRL + 'b', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(bold); }, this);
    menu->add("&Format/&Italic paragraph", FL_CTRL + 'i', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(italic); }, this);
    menu->add("&Format/Align &left", FL_CTRL + 'l', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(align_left); }, this);
    menu->add("&Format/Align &center", FL_CTRL + 'e', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(align_center); }, this);
    menu->add("&Format/Align &right", FL_CTRL + 'r', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(align_right); }, this);
    menu->add("&Format/&Justify", FL_CTRL + 'j', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(align_justify); }, this);
#ifdef TYPELIOR_PAGED_PREVIEW
    menu->add("&Edit/Cu&t", FL_CTRL + 'x', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(cut); }, this);
    menu->add("&Edit/&Copy", FL_CTRL + 'c', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(copy); }, this);
    menu->add("&Edit/&Paste", FL_CTRL + 'v', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(paste); }, this);
    menu->add("&Edit/Select &all", FL_CTRL + 'a', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(all); }, this);
    menu->add("&View/New &window", FL_CTRL + FL_SHIFT + 'n', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(new_shared_window); }, this);
    menu->add("&Insert/&Table...", FL_CTRL + FL_SHIFT + 't', [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(table_insert); }, this);
    menu->add("&Table/&Delete table", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(table_remove); }, this);
    menu->add("&Table/Insert row &above", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(row_above); }, this);
    menu->add("&Table/Insert row &below", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(row_below); }, this);
    menu->add("&Table/Insert column &left", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(column_left); }, this);
    menu->add("&Table/Insert column &right", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(column_right); }, this);
#endif
    menu->add("&File/Keep latest recovery only", 0, [](Fl_Widget*, void* p) {
        auto& app = *static_cast<Application*>(p);
        if (app.recovery_) app.recovery_->retain(1);
    }, this);
    ribbon_ = new fltk_ribbon::Ribbon(0, 28, 1100);
    ribbon_->callback([](Fl_Widget*, void* p) { static_cast<Application*>(p)->layout_chrome(); }, this);
    auto action_button = [&](const char* label, Command command, const char* icon = nullptr, int size = 18, bool large = false) -> Fl_Button* {
        auto* widget = new Fl_Css_Widget<fltk_toolbar::SvgButton>(presentation_.stylesheet(), 0, 0, 1, 1, label);
        widget->css_classes({"ribbon"});
        if (icon) {
            widget->svg(typelior::icons::themed(icon, dark_), size);
            widget->align(FL_ALIGN_INSIDE | (large ? FL_ALIGN_IMAGE_OVER_TEXT : FL_ALIGN_IMAGE_NEXT_TO_TEXT));
            icons_.push_back({widget, icon, size});
        }
        command_buttons_.push_back({widget, command});
        widget->callback([](Fl_Widget* source, void* context) {
            auto& app = *static_cast<Application*>(context);
            for (const auto& [widget, command] : app.command_buttons_)
                if (widget == source) { app.execute(command); return; }
        }, this);
        return widget;
    };
    auto button = [&](fltk_ribbon::Group& group, const char* label, Command command,
                      int x, int y, int width, int height, const char* icon = nullptr) -> Fl_Button* {
        auto* widget = action_button(label, command, icon, height > 40 ? 28 : 18, height > 40);
        group.add_control(*widget, x, y, width, height);
        return widget;
    };
    // Native menu behavior shares the action-button CSS, with compact content
    // insets so the label and standard FLTK arrow each retain their own space.
    auto ribbon_menu = [&](const char* label = nullptr) {
        auto* widget = new Fl_Css_Widget<Fl_Menu_Button>(presentation_.stylesheet(),0,0,1,1,label);
        widget->css_type("button"); widget->css_classes({"ribbon"});
        widget->box(fltk_css_detail::box_type(false));
        return widget;
    };
    auto& home = ribbon_->add_page("&Home");
    auto& history = home.add_group("History");
    auto& history_column = history.add_column(62);
    history_column.add_control(*action_button("Undo", undo, typelior::icons::undo));
    history_column.add_control(*action_button("Redo", redo, typelior::icons::redo));
#ifdef TYPELIOR_PAGED_PREVIEW
    auto& clipboard = home.add_group("Clipboard");
    clipboard.collapse_priority(0);
    auto& paste_column = clipboard.add_column(64);
    auto* paste_split = new fltk_ribbon::SplitButton(*action_button("Paste", paste, typelior::icons::paste, 28, true),*ribbon_menu());
    paste_menu_ = &paste_split->menu();
    paste_split->menu().add("Paste plain text", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(paste); }, this);
    paste_column.add_control(*paste_split, 3);
    auto& cut_column = clipboard.add_column(82);
    cut_column.add_control(*action_button("Cut", cut, typelior::icons::cut));
    cut_column.add_control(*action_button("Copy", copy, typelior::icons::copy));
#endif
    auto& font = home.add_group("Font");
    font.collapse_priority(10);
    auto& font_column = font.add_column(344,2);
    auto* font_row = new Fl_Group(0,0,344,28);
    font_choice_ = new Fl_Font_Chooser(0,0,156,28);
    typelior::configure_font_chooser(*font_choice_,presentation_);
    font_choice_->tooltip("Font family for selected text or new typing; blank means mixed or unavailable");
    font_choice_->callback([](Fl_Widget*,void* p) { static_cast<Application*>(p)->choose_font(); },this);
    font_size_ = new Fl_Input_Choice(160,0,54,28);
    typelior::configure_font_sizes(*font_size_);
    font_size_->when(FL_WHEN_CHANGED | FL_WHEN_NOT_CHANGED);
    font_size_->input()->when(FL_WHEN_ENTER_KEY_ALWAYS);
    font_size_->tooltip("Point size for selected text or new typing (1-200); Enter applies; empty means mixed");
    font_size_->callback([](Fl_Widget*,void* p) { static_cast<Application*>(p)->choose_size(); },this);
    auto* grow = action_button("A+",larger); grow->resize(218,0,24,28); grow->tooltip("Grow font");
    auto* shrink = action_button("A-",smaller); shrink->resize(244,0,24,28); shrink->tooltip("Shrink font");
    case_menu_ = ribbon_menu("Aa"); case_menu_->resize(270,0,40,28); case_menu_->tooltip("Change selected text case (requires a selection)");
    case_menu_->add("UPPERCASE",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->execute(case_upper); },this);
    case_menu_->add("lowercase",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->execute(case_lower); },this);
    case_menu_->add("tOGGLE cASE",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->execute(case_toggle); },this);
    auto* clear = action_button("",clear_font,typelior::icons::clear_format,18); clear->resize(314,0,28,28); clear->tooltip("Clear direct character formatting");
    font_row->resizable(nullptr); font_row->end(); font_column.add_control(*font_row);
    auto* character_row = new Fl_Group(0,0,344,28);
    auto toggle = [&](Command command,const char* svg,int x,const char* tooltip) {
        auto* button = action_button("",command,svg,18); button->resize(x,0,26,28);
        button->type(FL_TOGGLE_BUTTON); button->tooltip(tooltip); return button;
    };
    bold_button_ = toggle(bold,typelior::icons::bold,0,"Bold");
    italic_button_ = toggle(italic,typelior::icons::italic,28,"Italic");
    underline_button_ = action_button("",underline,typelior::icons::underline,18); underline_button_->type(FL_TOGGLE_BUTTON);
    auto* underline_split = new fltk_ribbon::SplitButton(*underline_button_,*ribbon_menu(),false); underline_split->resize(56,0,46,28);
    underline_button_->tooltip("Underline"); underline_split->menu().tooltip("Underline style");
    for (const auto& entry : {std::pair{"None",underline_none}, {"Single underline",underline_single}, {"Double underline",underline_double}})
        underline_split->menu().add(entry.first,0,[](Fl_Widget* widget,void* p) {
            auto& app = *static_cast<Application*>(p); auto& menu = *static_cast<Fl_Menu_Button*>(widget);
            app.execute(menu.value() == 0 ? underline_none : menu.value() == 1 ? underline_single : underline_double);
        },this);
    strike_button_ = toggle(strike,typelior::icons::strike,106,"Strikethrough");
    sub_button_ = toggle(subscript,typelior::icons::subscript,136,"Subscript");
    super_button_ = toggle(superscript,typelior::icons::superscript,166,"Superscript");
    auto color_split = [&](bool highlight,int x) {
        auto* action = action_button("",highlight ? font_highlight : font_ink,highlight ? typelior::icons::highlight : typelior::icons::font_color,18);
        icons_.back().color = true; icons_.back().highlight = highlight;
        action->tooltip(highlight ? "Apply last highlight color" : "Apply last font color");
        auto* picker = new Fl_Css_Widget<fltk_colorchooser::Button>(presentation_.stylesheet(),0,0,1,1);
        picker->css_type("button"); picker->css_classes({"ribbon"}); picker->box(fltk_css_detail::box_type(false));
        picker->kind(highlight ? fltk_colorchooser::Kind::highlight : fltk_colorchooser::Kind::text);
        picker->selected_color(highlight ? last_highlight_ : last_ink_);
        picker->translator([this](std::string_view id) { return presentation_.tr(id); });
        if (highlight) highlight_choice_ = picker; else ink_choice_ = picker;
        auto* split = new fltk_ribbon::SplitButton(*action,*picker,false); split->resize(x,0,48,28);
        split->menu().tooltip(highlight ? "Highlight color" : "Font color");
        picker->callback(highlight ? +[](Fl_Widget* widget,void* p) { static_cast<Application*>(p)->apply_color(true,static_cast<fltk_colorchooser::Button*>(widget)->selected_color()); }
            : +[](Fl_Widget* widget,void* p) { static_cast<Application*>(p)->apply_color(false,static_cast<fltk_colorchooser::Button*>(widget)->selected_color()); },this);
    };
    color_split(true,204); color_split(false,258);
    character_row->resizable(nullptr); character_row->end(); font_column.add_control(*character_row);
    auto* font_settings = new Fl_Css_Widget<fltk_ribbon::DialogLauncher>(presentation_.stylesheet(),0,0,16,16);
    font_settings->css_classes({"ribbon"}); font_settings->tooltip("Font formatting");
    font_settings->callback([](Fl_Widget*,void* p) { static_cast<Application*>(p)->font_dialog(); },this);
    font.launcher(*font_settings);
    auto& paragraph = home.add_group("Paragraph");
    paragraph.collapse_priority(20);
    auto& paragraph_column = paragraph.add_column(144, 2);
    auto* alignment_row = new Fl_Group(0, 0, 144, 28);
    int align_index = 0;
    for (const auto& item : {std::pair{align_left, Alignment::left}, {align_center, Alignment::center},
                            {align_right, Alignment::right}, {align_justify, Alignment::justified}}) {
        const char* label = item.first == align_left ? "Left" : item.first == align_center ? "Center" : item.first == align_right ? "Right" : "Justify";
        const char* svg = item.first == align_left ? typelior::icons::align_left : item.first == align_center ? typelior::icons::align_center :
                          item.first == align_right ? typelior::icons::align_right : typelior::icons::align_justify;
        auto* widget = action_button("", item.first, svg, 20);
        widget->resize(align_index * 36, 0, 32, 28);
        widget->tooltip(label);
        widget->type(FL_TOGGLE_BUTTON);
        alignment_buttons_.push_back({widget, item.second}); ++align_index;
    }
    alignment_row->resizable(nullptr); alignment_row->end();
    paragraph_column.add_control(*alignment_row);
    auto* indent_row = new Fl_Group(0, 0, 144, 28);
    auto* less = action_button("", indent_less, typelior::icons::indent_less, 20);
    less->resize(0, 0, 36, 28); less->tooltip("Decrease selected paragraph indents");
    auto* more = action_button("", indent_more, typelior::icons::indent_more, 20);
    more->resize(40, 0, 36, 28); more->tooltip("Increase selected paragraph indents");
    auto* settings = action_button("", paragraph_settings, typelior::icons::paragraph, 20);
    settings->resize(96, 0, 40, 28); settings->tooltip("Paragraph formatting");
    indent_row->resizable(nullptr); indent_row->end();
    paragraph_column.add_control(*indent_row);
    auto* launcher = new Fl_Css_Widget<fltk_ribbon::DialogLauncher>(presentation_.stylesheet(),0,0,16,16);
    launcher->css_classes({"ribbon"});
    command_buttons_.push_back({launcher,paragraph_settings});
    launcher->callback([](Fl_Widget*,void* p) { static_cast<Application*>(p)->execute(paragraph_settings); },this);
    launcher->tooltip("Paragraph formatting");
    paragraph.launcher(*launcher);
    auto& styles = home.add_group("Styles");
    styles.collapse_priority(30);
    auto& gallery_column = styles.add_column(300);
    style_gallery_ = new fltk_ribbon::Gallery(0, 0, 300, 64);
    gallery_column.add_control(*style_gallery_, 3);
    style_gallery_->expander().tooltip("More paragraph styles");
    for (auto preset : {typelior::ParagraphPreset::normal, typelior::ParagraphPreset::heading1, typelior::ParagraphPreset::title,
                        typelior::ParagraphPreset::heading2, typelior::ParagraphPreset::subtitle, typelior::ParagraphPreset::quote}) {
        auto* widget = new fltk_ribbon::GalleryItem(0, 0, 1, 1, typelior::preset_style(preset).name.c_str());
        style_gallery_->add_item(*widget, 88);
        style_buttons_.push_back({widget, preset});
        widget->context_menu([this,preset](fltk_ribbon::GalleryItem& anchor) {
            refresh_style_pane(); return style_pane_->menu(anchor,typelior::preset_definition(preset).key);
        });
        widget->callback([](Fl_Widget* source, void* p) {
            auto& app = *static_cast<Application*>(p);
            for (const auto& [button, preset] : app.style_buttons_) if (button == source) { app.choose_style(preset); return; }
        }, this);
    }
    auto* manage = new Fl_Css_Widget<fltk_ribbon::DialogLauncher>(presentation_.stylesheet(),0,0,16,16);
    manage->css_classes({"ribbon"});
    manage->tooltip("Styles pane");
    manage->callback([](Fl_Widget*, void* context) { static_cast<Application*>(context)->show_styles(); }, this);
    styles.launcher(*manage);
    menu->add("&Format/&Styles...", 0, [](Fl_Widget*, void* context) { static_cast<Application*>(context)->manage_styles(); }, this);
    menu->add("&View/&Styles pane",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->show_styles(); },this);
    menu->add("&Format/&Paragraph...", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->paragraph_dialog(); }, this);
#ifdef TYPELIOR_PAGED_PREVIEW
    auto& insert_page = ribbon_->add_page("&Insert");
    auto& tables = insert_page.add_group("Tables", 156);
    button(tables, "Table...", table_insert, 0, 0, 138, 60, typelior::icons::table);
    auto& view_page = ribbon_->add_page("&View");
    auto& zoom = view_page.add_group("Zoom", 216);
    button(zoom, "Zoom in", zoom_in, 0, 0, 96, 28);
    button(zoom, "Zoom out", zoom_out, 102, 0, 96, 28);
    button(zoom, "Fit width", fit_width, 0, 33, 198, 28);
    auto& workspace = view_page.add_group("Workspace", 228);
    button(workspace, "New window", new_shared_window, 0, 0, 210, 28);
    button(workspace, "Dark workspace", toggle_dark, 0, 33, 210, 28)->type(FL_TOGGLE_BUTTON);
    table_page_ = &ribbon_->add_page("Table &tools");
    auto& table_actions = table_page_->add_group("Table", 168);
    button(table_actions, "Delete table", table_remove, 0, 0, 150, 60, typelior::icons::remove_table);
    auto& rows = table_page_->add_group("Rows", 186);
    button(rows, "Insert above", row_above, 0, 0, 168, 28);
    button(rows, "Insert below", row_below, 0, 33, 168, 28);
    auto& columns = table_page_->add_group("Columns", 186);
    button(columns, "Insert left", column_left, 0, 0, 168, 28);
    button(columns, "Insert right", column_right, 0, 33, 168, 28);
    ribbon_->available(*table_page_, false);
#endif
    menu->add("&View/Collapse &ribbon", FL_CTRL + FL_F + 1, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(toggle_ribbon); }, this);
    menu->add("&View/Focus ribbon", FL_F + 6, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(focus_ribbon); }, this);
#ifdef TYPELIOR_PAGED_PREVIEW
    typelior::font_catalog().ensure_document(document_->snapshot());
    session_ = std::make_shared<LayoutSession>(document_, typelior::font_catalog().bindings());
    font_generation_ = typelior::font_catalog().generation();
    left_ = new Fl_Paged_Writer_View(0, 194, 1100, 540, session_);
    left_->zoom(1.0);
    active_ = left_;
    menu->add("&View/Zoom &in", FL_CTRL + '+', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->execute(zoom_in);
    }, this);
    menu->add("&View/Zoom &out", FL_CTRL + '-', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->execute(zoom_out);
    }, this);
    menu->add("&View/Fit page &width", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(fit_width); }, this);
    menu->add("&View/&Dark workspace", 0, [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->execute(toggle_dark);
    }, this);
#else
    left_ = new Fl_Writer_View(0, 194, 1100, 540, document_);
#endif
#ifdef TYPELIOR_PAGED_PREVIEW
    auto changed_selection = [](Fl_Widget* widget, void* p) {
        auto& app = *static_cast<Application*>(p);
        app.active_ = static_cast<Fl_Paged_Writer_View*>(widget);
        app.selection();
    };
    left_->callback(changed_selection, this);
#else
    left_->callback([](Fl_Widget*, void* p) { static_cast<Application*>(p)->selection(); }, this);
#endif
    style_pane_ = std::make_unique<typelior::StylePane>(presentation_,[this](auto command,std::string key) { queue_style(command,std::move(key)); });
    dock_host_ = new fltk_dock::Host(0,194,1100,540); dock_host_->center(*left_);
    style_dock_ = &dock_host_->add_panel("styles","Styles",style_pane_->widget(),fltk_dock::Side::Right,320);
    dock_host_->open(*style_dock_,false);
    style_dock_->resize_callback([this] { style_pane_->layout(); });
    status_ = new Fl_Box(12, 736, 1076, 28);
    status_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    auto* notice = new Fl_Box(12, 766, 1076, 24,
#ifdef TYPELIOR_PAGED_PREVIEW
        "Character: selection or new typing  |  Paragraph: alignment and indents  |  Ctrl+wheel: zoom"
#else
        "Diagnostic mode: use the paragraph formatting toolbar. Direct typing requires the paginated view."
#endif
        );
    notice->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    window_.end();
    window_.resizable(dock_host_);
    window_.size_range(600, 450);
    window_.callback([](Fl_Widget*, void* p) {
        if (Fl::callback_reason()!=FL_REASON_CANCELLED) static_cast<Application*>(p)->close();
    },this);
    if (!smoke_) {
        preferences_=std::make_unique<Fl_Preferences>(Fl_Preferences::USER_L,"hdijkema","Typelior");
        start_maximized_=fltk_utils::restore_window(window_,*preferences_,"main");
    }
    selection();
    connection_ = document_->observe(changed, this);
    for (int i = 0; i < menu_->size(); ++i)
        if (menu_->text(i)) menu_ids_.push_back({i, menu_->text(i)});
    auto labels = [&](auto& self, Fl_Group& group) -> void {
        for (int i = 0; i < group.children(); ++i) {
            auto* child = group.child(i);
            if (style_pane_ && child == &style_pane_->widget()) continue;
            if (child != status_ && child->label() && *child->label()) label_ids_.push_back({child, child->label()});
            if (child != bold_button_ && child != italic_button_ && child->tooltip()) tooltip_ids_.push_back({child, child->tooltip()});
            if (auto* nested = dynamic_cast<Fl_Group*>(child); nested && child != left_) self(self, *nested);
        }
    };
    labels(labels, window_);
    retranslate(); theme(false);
    layout_chrome();
    if (!smoke || !recovery_override.empty()) {
        recovery_ = std::make_unique<typelior::RecoveryStore>(recovery_path, document_, recovery_sequence);
        Fl::add_timeout(.25, poll, this);
    }
}

// Definition edits/undo change sample fonts; ordinary text revisions do not.
void Application::refresh_style_previews() {
    const auto state = document_->snapshot();
    if (gallery_initialized_ && gallery_definitions_ == state->styles) return;
    gallery_definitions_ = state->styles; gallery_initialized_ = true;
    for (const auto& [button, preset] : style_buttons_) {
        auto style = typelior::preset_style(preset);
        const auto key = typelior::preset_definition(preset).key;
        for (const auto& entry : document_->snapshot()->styles) if (entry.key == key) { style = resolve_named_style(*document_->snapshot(), entry.id); break; }
        button->copy_label(presentation_.tr(style.name.c_str()).c_str());
        const auto character = style.character;
        Fl_Font face = character.family == "Liberation Serif" ? FL_TIMES : character.family == "Liberation Mono" ? FL_COURIER : FL_HELVETICA;
        if (character.bold) face += 1;
        if (character.italic) face += 2;
        button->labelfont(FL_HELVETICA);
        button->labelsize(11);
        button->preview("AaBbCc", face, std::clamp(static_cast<int>(character.size / 20), 14, 22));
    }
    for (auto& binding : extra_styles_) {
        const auto found = std::find_if(state->styles.begin(),state->styles.end(),[&](const auto& style) { return style.key == binding->key; });
        style_gallery_->visible(*binding->button,binding->wanted && found != state->styles.end());
        if (found == state->styles.end()) continue;
        const auto style = resolve_named_style(*state,found->id);
        binding->button->copy_label(presentation_.tr(style.name).c_str());
        Fl_Font face = style.character.family == "Liberation Serif" ? FL_TIMES : style.character.family == "Liberation Mono" ? FL_COURIER : FL_HELVETICA;
        if (style.character.bold) face += 1;
        if (style.character.italic) face += 2;
        binding->button->preview("AaBbCc",face,std::clamp(static_cast<int>(style.character.size/20),14,22));
    }

}

// UI-only theme changes never enter the document, font plan or layout session.
void Application::theme(bool dark) {
    presentation_.apply(window_, dark); dark_ = dark;
    bold_button_->labelfont(FL_HELVETICA_BOLD);
    italic_button_->labelfont(FL_HELVETICA_ITALIC);
    const auto selected_button = dark ? fl_rgb_color(71, 116, 168) : fl_rgb_color(214, 230, 249);
    for (const auto& [widget, command] : command_buttons_)
        if (auto* button = dynamic_cast<Fl_Button*>(widget); button && button->type() == FL_TOGGLE_BUTTON) button->selection_color(selected_button);
    for (const auto& [button, preset] : style_buttons_) button->selection_color(selected_button);
    for (const auto& binding : extra_styles_) binding->button->selection_color(selected_button);
    refresh_style_previews();
    if (style_dock_ && style_dock_->is_floating()) presentation_.apply(*style_dock_,dark);
    refresh_style_pane();
    for (const auto& icon : icons_) icon.button->svg(icon.color ? typelior::icons::accented(icon.markup,dark,icon.highlight ? last_highlight_ : last_ink_,icon.highlight) : typelior::icons::themed(icon.markup, dark), icon.size);
    ribbon_->layout();
#ifdef TYPELIOR_PAGED_PREVIEW
    left_->dark_workspace(dark);
    for (auto& extra : extra_windows_) { presentation_.apply(*extra.window, dark); extra.view->dark_workspace(dark); }
#endif
}

// Copy translated strings before the callback returns. Labels can be reloaded at
// runtime without reconstructing widgets or replacing authored document text.
void Application::retranslate() {
    for (const auto& [widget, id] : label_ids_) widget->copy_label(presentation_.tr(id).c_str());
    for (const auto& [widget, id] : tooltip_ids_) widget->copy_tooltip(presentation_.tr(id).c_str());
    for (const auto& [index, id] : menu_ids_) menu_->replace(index, presentation_.tr(id).c_str());
    if (paste_menu_) paste_menu_->replace(0, presentation_.tr("Paste plain text").c_str());
#ifdef TYPELIOR_PAGED_PREVIEW
    left_->pending_label(presentation_.tr("Laying out document..."));
    for (auto& extra : extra_windows_) extra.view->pending_label(presentation_.tr("Laying out document..."));
#endif
    if (style_pane_) style_pane_->retranslate();
    ribbon_->layout();
    window_.redraw();
}

// Collapse/expand changes only chrome geometry; page selection does not resize
// an unchanged editor or request a full document repaint.
void Application::layout_chrome() {
    if (!left_ || !status_) return;
    const int top = ribbon_->y() + ribbon_->h();
    const int height = std::max(1, status_->y() - top - 2);
    if (dock_host_->y() == top && dock_host_->h() == height && dock_host_->w() == window_.w()) return;
    dock_host_->resize(0,top,window_.w(),height);
    window_.init_sizes(); window_.redraw();
}

// Keep active shared-window targeting independent of the ribbon's keyboard focus.
TextRange Application::format_range() const {
#ifdef TYPELIOR_PAGED_PREVIEW
    return active_->selection();
#else
    const auto id = left_->selected_paragraph();
    return {{{id, 0}}, {{id, find_paragraph(*document_->snapshot(), id).text.size()}}};
#endif
}

// Character state follows exact selection/typing attributes; paragraph properties
// retain touched-paragraph scope. There is still only one canonical text model.
typelior::ParagraphFormat Application::format_values() const {
    auto values = typelior::paragraph_format(document_->snapshot(), format_range());
#ifdef TYPELIOR_PAGED_PREVIEW
    const auto characters = active_->editor().character_format();
    values.family = characters.family; values.size = characters.size;
    values.bold = characters.bold; values.italic = characters.italic;
    values.underline = characters.underline; values.strike = characters.strike;
    values.color = characters.color; values.highlight = characters.highlight; values.script = characters.script;
    values.underline_color = characters.underline_color;
    values.shadow = characters.shadow;
    values.outline = characters.outline;
    values.emboss = characters.emboss;
    values.engrave = characters.engrave;
    values.small_caps = characters.small_caps;
    values.all_caps = characters.all_caps;
    values.hidden = characters.hidden;
    values.scale_percent = characters.scale_percent;
    values.tracking = characters.tracking;
    values.baseline_raise = characters.baseline_raise;
    values.kerning = characters.kerning;
    values.kerning_minimum = characters.kerning_minimum;
#endif
    return values;
}

// Automated smoke must expose unexpected command failures to its caller rather
// than wait forever in a native alert. Interactive runs retain translated alerts.
void Application::report_error(const std::exception& error) {
    if (smoke_) throw;
    fl_alert("%s",presentation_.tr(error.what()).c_str());
}

// Each control uses its own semantic scope. Current controls never submit mixed
// character/paragraph patches, keeping one command/undo boundary per authored action.
void Application::formatting(const typelior::ParagraphFormatPatch& patch) {
    try {
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->editor().break_group();
        const bool character = patch.family || patch.size || patch.bold || patch.italic || patch.underline || patch.strike || patch.color || patch.highlight || patch.script || patch.underline_color || patch.shadow || patch.outline || patch.emboss || patch.engrave || patch.small_caps || patch.all_caps || patch.hidden || patch.scale_percent || patch.tracking || patch.baseline_raise || patch.kerning || patch.kerning_minimum;
        const bool paragraph = patch.alignment || patch.before || patch.after || patch.left || patch.right || patch.first || patch.page_break_before || patch.tabs;
        if (character && paragraph) throw std::logic_error("Character and paragraph controls require separate commands");
        if (character) {
            // Validate exact resources on a private candidate before changing authored state.
            auto validation = std::make_shared<Document>(document_->checkpoint());
            TextEditor editor(validation); editor.select(active_->editor().selection());
            const auto insertion = active_->editor().insertion_style();
            if (editor.selection().first.position.paragraph == editor.selection().last.position.paragraph && editor.selection().first.position.byte_offset == editor.selection().last.position.byte_offset)
                editor.format_characters(character_patch(insertion));
            editor.format_characters({patch.family, patch.size, patch.bold, patch.italic,patch.underline,patch.strike,patch.color,patch.highlight,patch.script,patch.underline_color,patch.shadow,patch.outline,patch.emboss,patch.engrave,patch.small_caps,patch.all_caps,patch.hidden,patch.scale_percent,patch.tracking,patch.baseline_raise,patch.kerning,patch.kerning_minimum});
            typelior::font_catalog().ensure(editor.insertion_style());
            typelior::font_catalog().ensure_document(validation->snapshot());
            sync_font_resources();
            active_->editor().format_characters({patch.family, patch.size, patch.bold, patch.italic,patch.underline,patch.strike,patch.color,patch.highlight,patch.script,patch.underline_color,patch.shadow,patch.outline,patch.emboss,patch.engrave,patch.small_caps,patch.all_caps,patch.hidden,patch.scale_percent,patch.tracking,patch.baseline_raise,patch.kerning,patch.kerning_minimum});
        }
        else typelior::apply_format(*document_, format_range(), patch);
#else
        typelior::apply_format(*document_, format_range(), patch);
#endif
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->focus_editor();
#endif
        status();
    } catch (const std::exception& error) { report_error(error); }
}

void Application::choose_font() {
    if (font_choice_->value() < 0 || static_cast<std::size_t>(font_choice_->value()) >= typelior::font_families().size()) return;
    typelior::ParagraphFormatPatch patch; patch.family = typelior::font_families().at(static_cast<std::size_t>(font_choice_->value())); formatting(patch);
}

// A confirmed palette/dialog color updates the last-color swatch and canonical
// selection/typing patch. Browsing and cancellation never reach this command.
void Application::apply_color(bool highlight,std::uint32_t color) {
    try {
        static_assert(fltk_colorchooser::automatic == automatic_color);
        if (color > automatic_color) throw std::invalid_argument("Invalid RGB color");
        if (highlight) last_highlight_ = color; else last_ink_ = color;
        if (highlight) highlight_choice_->selected_color(color); else ink_choice_->selected_color(color);
        for (const auto& icon : icons_) if (icon.color) icon.button->svg(typelior::icons::accented(icon.markup,dark_,icon.highlight ? last_highlight_ : last_ink_,icon.highlight),icon.size);
        typelior::ParagraphFormatPatch patch;
        if (highlight) patch.highlight = color; else patch.color = color;
        formatting(patch);
    } catch (const std::exception& error) { report_error(error); }
}

// Reuse the Font property editor over a private selection patch. Mixed/empty
// properties mean keep existing; no named style is registered by this workflow.
void Application::font_dialog() {
    try {
        const auto values = format_values(); NamedStyle draft; draft.name = "Selected text";
        draft.character = {values.family,values.size,values.bold,values.italic,values.underline,values.strike,values.color,values.highlight,values.script,
            values.underline_color,values.shadow,values.outline,values.emboss,values.engrave,values.small_caps,values.all_caps,values.hidden,values.scale_percent,values.tracking,values.baseline_raise,values.kerning,values.kerning_minimum};
        if (!typelior::edit_style_properties(typelior::StylePropertyPage::font,draft,document_->snapshot(),presentation_,dark_,true)) return;
        const auto& c = draft.character; typelior::ParagraphFormatPatch patch;
        patch.family = c.family; patch.size = c.size; patch.bold = c.bold; patch.italic = c.italic;
        patch.underline = c.underline; patch.strike = c.strike; patch.color = c.color; patch.highlight = c.highlight; patch.script = c.script;
        patch.underline_color = c.underline_color;
        patch.shadow = c.shadow;
        patch.outline = c.outline;
        patch.emboss = c.emboss;
        patch.engrave = c.engrave;
        patch.small_caps = c.small_caps;
        patch.all_caps = c.all_caps;
        patch.hidden = c.hidden;
        patch.scale_percent = c.scale_percent;
        patch.tracking = c.tracking;
        patch.baseline_raise = c.baseline_raise;
        patch.kerning = c.kerning;
        patch.kerning_minimum = c.kerning_minimum;
        formatting(patch);
    } catch (const std::exception& error) { report_error(error); }
}

void Application::choose_size() {
    try {
        const auto size = typelior::parse_points(font_size_->value());
        if (size && (*size < 20 || *size > 4000)) throw std::invalid_argument("Font size must be between 1 and 200 points");
        font_size_->clear_changed();
        if (!size) { status(); return; }
        typelior::ParagraphFormatPatch patch; patch.size = *size; formatting(patch);
    } catch (const std::exception& error) {
        report_error(error);
        font_size_->input()->take_focus(); font_size_->input()->insert_position(0, font_size_->input()->size());
    }
}

// Preset names are persisted semantic labels; translated gallery captions are UI.
void Application::choose_style(typelior::ParagraphPreset preset) {
    try {
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->editor().break_group();
        Document validation(document_->checkpoint());
        typelior::apply_preset(validation, format_range(), preset);
        typelior::font_catalog().ensure_document(validation.snapshot()); sync_font_resources();
#endif
        typelior::apply_preset(*document_, format_range(), preset);
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->editor().clear_typing_format();
        active_->focus_editor();
#endif
        status();
    } catch (const std::exception& error) { report_error(error); }
}

// New resources invalidate shared layout once, without replacing any view/history.
void Application::sync_font_resources() {
#ifdef TYPELIOR_PAGED_PREVIEW
    auto& catalog = typelior::font_catalog();
    if (catalog.generation() != font_generation_) {
        session_->set_fonts(catalog.bindings()); font_generation_ = catalog.generation();
    }
#endif
}


// A style key identifies the same definition in the ribbon, pane and dialogs.
fltk_ribbon::GalleryItem* Application::gallery_item(const std::string& key) const {
    for (const auto& [button,preset] : style_buttons_) if (typelior::preset_definition(preset).key == key) return button;
    for (const auto& binding : extra_styles_) if (binding->key == key) return binding->button;
    return nullptr;
}
void Application::show_styles() {
    refresh_style_pane(); dock_host_->open(*style_dock_,true); style_pane_->layout();
}

// Recompute style/usage metadata once per document revision, using authored body/
// nested-cell order. Plain typing never rebuilds unchanged row previews.
void Application::refresh_style_pane() {
    if (!style_pane_) return;
    const auto state = document_->snapshot();
    if (pane_revision_ != state->revision) {
        pane_entries_.clear();
        std::unordered_map<StyleId,std::size_t> uses;
        std::unordered_map<std::string,std::size_t> legacy;
        for (auto id : typelior::body_paragraphs(state)) {
            const auto& p = find_paragraph(*state,id);
            if (p.style_definition) ++uses[p.style_definition]; else ++legacy[p.style.name];
        }
        auto add = [&](NamedStyle definition) {
            typelior::StyleEntry entry; entry.definition = std::move(definition);
            entry.resolved = typelior::style_draft_values(state,entry.definition);
            entry.uses = entry.definition.id ? uses[entry.definition.id] : legacy[entry.definition.name];
            if (auto* tile = gallery_item(entry.definition.key)) entry.gallery = style_gallery_->visible(*tile);
            entry.removable = entry.definition.id && !entry.definition.key.starts_with("preset-") &&
                std::none_of(state->styles.begin(),state->styles.end(),[&](const auto& other) {
                    return other.id != entry.definition.id && (other.based_on == entry.definition.id || other.next == entry.definition.id);
                });
            pane_entries_.push_back(std::move(entry));
        };
        for (auto preset : typelior::paragraph_presets) {
            auto definition = typelior::preset_definition(preset);
            for (const auto& existing : state->styles) if (existing.key == definition.key) { definition = existing; break; }
            add(std::move(definition));
        }
        for (const auto& existing : state->styles)
            if (std::none_of(pane_entries_.begin(),pane_entries_.end(),[&](const auto& entry) { return entry.definition.key == existing.key; })) add(existing);
    }
    const auto values = typelior::paragraph_format(state,format_range());
    std::string selected;
    for (const auto& entry : pane_entries_)
        if (entry.definition.id ? values.style_id == entry.definition.id : values.style == entry.definition.name) selected = entry.definition.key;
    if (style_pane_->refresh(pane_entries_,std::move(selected),dark_)) pane_revision_ = state->revision;
}

// Defer commands until a native item/menu and expanded gallery have unwound.
// The timer is removed by Application destruction; keys contain no widget pointers.
void Application::queue_style(typelior::StyleCommand command,std::string key) {
    style_commands_.push_back({command,std::move(key)});
    Fl::remove_timeout(style_dispatch,this); Fl::add_timeout(0,style_dispatch,this);
}
void Application::style_dispatch(void* context) {
    auto& app = *static_cast<Application*>(context);
    auto pending = std::move(app.style_commands_); app.style_commands_.clear();
    for (const auto& [command,key] : pending) app.style_action(command,key);
}

// Every document action validates resources and commits against its captured
// revision. Pane/gallery membership and navigation are separate UI-only actions.
void Application::style_action(typelior::StyleCommand command,const std::string& key) {
    using Action = typelior::StyleCommand;
    try {
        if (command == Action::create) { manage_styles({},true); return; }
        if (command == Action::clear) { choose_style(typelior::ParagraphPreset::normal); return; }
        if (command == Action::modify) { manage_styles(key); return; }
        refresh_style_pane();
        const auto found = std::find_if(pane_entries_.begin(),pane_entries_.end(),[&](const auto& entry) { return entry.definition.key == key; });
        if (found == pane_entries_.end()) throw std::invalid_argument("Style no longer exists");
        auto definition = found->definition;
        const auto state = document_->snapshot();
        if (command == Action::gallery) {
            auto* tile = gallery_item(key);
            if (!tile) {
                auto binding = std::make_unique<ExtraStyle>(); binding->app = this; binding->key = key;
                auto* previous = Fl_Group::current(); Fl_Group::current(nullptr);
                tile = new fltk_ribbon::GalleryItem(0,0,88,64,presentation_.tr(definition.name).c_str()); Fl_Group::current(previous);
                binding->button = tile;
                tile->callback([](Fl_Widget*,void* p) { auto& value = *static_cast<ExtraStyle*>(p); value.app->queue_style(Action::apply,value.key); },binding.get());
                tile->context_menu([this,key](fltk_ribbon::GalleryItem& anchor) { refresh_style_pane(); return style_pane_->menu(anchor,key); });
                style_gallery_->add_item(*tile,88); extra_styles_.push_back(std::move(binding)); gallery_initialized_ = false;
            } else {
                const bool visible = !style_gallery_->visible(*tile); style_gallery_->visible(*tile,visible);
                for (auto& binding : extra_styles_) if (binding->key == key) binding->wanted = visible;
            }
            pane_revision_ = UINT64_MAX; status(); return;
        }
        if (command == Action::next_use) {
#ifdef TYPELIOR_PAGED_PREVIEW
            const auto order = typelior::body_paragraphs(state);
            auto current = std::find(order.begin(),order.end(),active_->selected_paragraph());
            const auto start = current == order.end() ? 0 : static_cast<std::size_t>(current-order.begin()+1);
            for (std::size_t step = 0; step < order.size(); ++step) {
                const auto& p = find_paragraph(*state,order[(start+step)%order.size()]);
                if (definition.id ? p.style_definition == definition.id : !p.style_definition && p.style.name == definition.name) {
                    active_->select({{{p.id,0}},{{p.id,p.text.size()}}}); active_->focus_editor(); status(); return;
                }
            }
#endif
            return;
        }
        if (command == Action::rename) {
            const auto prompt = presentation_.tr("Style name");
            const auto* name = fl_input("%s",definition.name.c_str(),prompt.c_str());
            if (!name) return;
            definition.name = name;
        }
        if (command == Action::update) {
#ifdef TYPELIOR_PAGED_PREVIEW
            definition.character = character_patch(active_->editor().insertion_style());
            const auto& layout = find_paragraph(*state,active_->selected_paragraph()).style.layout;
#else
            const auto& p = find_paragraph(*state,left_->selected_paragraph());
            definition.character = character_patch(p.style.character); const auto& layout = p.style.layout;
#endif
            definition.layout = {layout.alignment,layout.space_before,layout.space_after,layout.left_indent,layout.right_indent,layout.first_line_indent,layout.tabs,layout.page_break_before};
        }
        const auto targets = command == Action::apply ? typelior::paragraph_targets(state,format_range()) : std::vector<ParagraphId>{};
        auto mutation = [&](Edit& edit) {
            auto id = definition.id;
            if (command == Action::remove) { edit.remove_named_style(id); return; }
            if (!id) {
                bool preset_found = false;
                if (command == Action::apply) for (auto preset : typelior::paragraph_presets)
                    if (typelior::preset_definition(preset).key == definition.key) { id = typelior::ensure_preset(edit,preset); preset_found = true; break; }
                if (!preset_found) id = edit.add_named_style(definition);
            } else if (command != Action::apply) edit.update_named_style(definition);
            for (auto target : targets) edit.apply_named_style(target,id);
        };
#ifdef TYPELIOR_PAGED_PREVIEW
        Document validation({state,document_->checkpoint().next_id}); validation.edit("Validate style action",mutation);
        typelior::font_catalog().ensure_document(validation.snapshot()); sync_font_resources();
#endif
        document_->edit(state->revision,"Style action",mutation);
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->editor().break_group(); active_->editor().clear_typing_format(); active_->focus_editor();
#endif
        status();
    } catch (const std::exception& error) { report_error(error); }
}

// Dialog drafts are private; Save/Apply/Delete becomes one revision-checked edit.
void Application::manage_styles(std::string key,bool create) {
    try {
        const auto state = document_->snapshot();
        const auto range = format_range();
        const auto values = typelior::paragraph_format(state, range);
        if (auto change = typelior::edit_styles(state, values.style_id.value_or(0), presentation_, dark_,key,create)) {
            const auto targets = change->action == typelior::StyleAction::apply ? typelior::paragraph_targets(state, range) : std::vector<ParagraphId>{};
            auto action = [&](Edit& edit) {
                auto style = change->definition;
                if (change->action == typelior::StyleAction::remove) edit.remove_named_style(style.id);
                else {
                    if (style.id) edit.update_named_style(style);
                    else style.id = edit.add_named_style(style);
                    for (auto target : targets) edit.apply_named_style(target, style.id);
                }
            };
#ifdef TYPELIOR_PAGED_PREVIEW
            Document validation({state, document_->checkpoint().next_id});
            validation.edit("Validate style fonts", action);
            typelior::font_catalog().ensure_document(validation.snapshot());
            sync_font_resources();
#endif
            document_->edit(state->revision, "Manage paragraph style", action);
#ifdef TYPELIOR_PAGED_PREVIEW
            active_->editor().break_group(); active_->editor().clear_typing_format();
#endif
        }
        theme(dark_); status();
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->focus_editor();
#endif
    } catch (const std::exception& error) { report_error(error); }
}

// Reuse the private style-property editor; its optional result preserves each
// mixed target and only the validated paragraph group reaches the command layer.
void Application::paragraph_dialog() {
    try {
        const auto values=typelior::paragraph_format(document_->snapshot(),format_range());
        NamedStyle draft; draft.name="Selected paragraphs"; draft.based_on=values.style_id.value_or(0);
#ifdef TYPELIOR_PAGED_PREVIEW
        draft.character=character_patch(active_->editor().insertion_style());
#endif
        draft.layout.alignment=values.alignment; draft.layout.space_before=values.before; draft.layout.space_after=values.after;
        draft.layout.left_indent=values.left; draft.layout.right_indent=values.right; draft.layout.first_line_indent=values.first;
        draft.layout.page_break_before=values.page_break_before; draft.layout.tabs=values.tabs;
        if(typelior::edit_style_properties(typelior::StylePropertyPage::paragraph,draft,document_->snapshot(),presentation_,dark_,true)) {
            const auto& layout=draft.layout; typelior::ParagraphFormatPatch patch;
            patch.alignment=layout.alignment; patch.before=layout.space_before; patch.after=layout.space_after;
            patch.left=layout.left_indent; patch.right=layout.right_indent; patch.first=layout.first_line_indent;
            patch.page_break_before=layout.page_break_before; patch.tabs=layout.tabs;
            formatting(patch);
        }
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->focus_editor();
#endif
    } catch (const std::exception& error) { report_error(error); }
}

#ifdef TYPELIOR_PAGED_PREVIEW
// Host action shared by the dialog and smoke path. The widget owns caret reveal;
// the engine owns the atomic table split/insert, cell styles and history.
void Application::insert_table(std::size_t rows, std::size_t columns) {
    active_->insert_table(rows, columns); active_->focus_editor();
}

// A secondary window shares document/layout/history and owns only its own widgets.
void Application::new_window() {
    auto window = std::make_unique<Fl_Double_Window>(800, 750, "Typelior | Shared document");
    auto* view = new Fl_Paged_Writer_View(0, 0, 800, 750, session_);
    window->end(); window->resizable(view); window->size_range(400, 300);
    view->callback([](Fl_Widget* widget, void* context) {
        auto& app = *static_cast<Application*>(context);
        // A closing window may still have queued native events. Only a visible,
        // registered view may become the active editor for shared commands.
        const auto live = std::find_if(app.extra_windows_.begin(),app.extra_windows_.end(),
            [widget](const auto& extra) { return extra.view == widget && extra.window->shown(); });
        if (live == app.extra_windows_.end()) return;
        app.active_ = static_cast<Fl_Paged_Writer_View*>(widget); app.status();
    }, this);
    window->callback([](Fl_Widget* widget, void* context) {
        if (Fl::callback_reason()==FL_REASON_CANCELLED) return;
        auto& app = *static_cast<Application*>(context);
        const auto item = std::find_if(app.extra_windows_.begin(), app.extra_windows_.end(),
            [widget](const auto& extra) { return extra.window.get() == widget; });
        if (item != app.extra_windows_.end()) {
            item->view->callback(static_cast<Fl_Callback*>(nullptr));
            if (app.active_ == item->view) app.active_ = app.left_;
            item->window->hide();
            auto* closing = item->window.release(); app.extra_windows_.erase(item);
            Fl::delete_widget(closing);
        }
    }, this);
    presentation_.apply(*window, dark_); view->dark_workspace(dark_);
    view->pending_label(presentation_.tr("Laying out document..."));
    auto* shown = window.get();
    extra_windows_.push_back({std::move(window), view});
    shown->show();
}
#endif

// Replacing a transient handle is selection movement, not a content/history edit.
void Application::selection() {
    try {
#ifdef TYPELIOR_PAGED_PREVIEW
        const auto id = active_->selected_paragraph();
#else
        const auto id = left_->selected_paragraph();
#endif
        for (const auto& p : document_->snapshot()->paragraphs) {
            if (p->id == id) {
                range_ = document_->track({{{id, 0}}, {{id, p->text.size()}}});
                break;
            }
        }
        status();
    } catch (const std::exception& error) { report_error(error); }
}

// Surface authored formatting and tracked selection metadata. The status text
// never substitutes for canonical page geometry in either view mode.
void Application::status() {
    refresh_style_previews();
    refresh_style_pane();
    const auto state = document_->snapshot();
    std::string message = "Revision " + std::to_string(state->revision) +
        " | Paragraphs " + std::to_string(state->paragraphs.size());
#ifdef TYPELIOR_PAGED_PREVIEW
    const auto selected = active_->selected_paragraph();
#else
    const auto selected = left_->selected_paragraph();
#endif
    const auto values = format_values();
    if (values.family && values.size) message += " | " + *values.family + " " + typelior::point_text(values.size) + " pt";
    int family = -1;
    for (std::size_t i = 0; i < typelior::font_families().size(); ++i) if (values.family == typelior::font_families()[i]) family = static_cast<int>(i);
    if (font_choice_->value() != family) font_choice_->value(family);
    const auto size_text = typelior::point_text(values.size);
    if (!(font_size_->contains(Fl::focus()) && font_size_->changed()) && std::string_view(font_size_->value()) != size_text) {
        font_size_->value(size_text.c_str()); font_size_->update_menubutton(); font_size_->clear_changed();
    }
    for (const auto& [item, preset] : style_buttons_) {
        const auto key = typelior::preset_definition(preset).key;
        StyleId definition = 0;
        auto name = typelior::preset_style(preset).name;
        for (const auto& entry : state->styles) if (entry.key == key) { definition = entry.id; name = entry.name; break; }
        const auto caption = presentation_.tr(name.c_str());
        if (caption != item->label()) item->copy_label(caption.c_str());
        const bool selected_style = values.style_id == definition && (definition || values.style == name);
        const bool newly_selected = selected_style && !item->value();
        item->value(selected_style);
        if (newly_selected) style_gallery_->reveal(*item);
    }
    for (auto& binding : extra_styles_) {
        bool selected_style = false;
        for (const auto& entry : state->styles) if (entry.key == binding->key) selected_style = values.style_id == entry.id;
        if (bool(binding->button->value()) != selected_style) { binding->button->value(selected_style); binding->button->redraw(); }
    }
    bold_button_->value(values.bold.value_or(false)); italic_button_->value(values.italic.value_or(false));
    underline_button_->value(values.underline && *values.underline != TextLine::none);
    strike_button_->value(values.strike && *values.strike != TextLine::none);
    super_button_->value(values.script == ScriptPosition::superscript);
    sub_button_->value(values.script == ScriptPosition::subscript);
    ink_choice_->selected_color(values.color.value_or(automatic_color));
    highlight_choice_->selected_color(values.highlight.value_or(automatic_color));
    highlight_choice_->contrast_color(values.color.value_or(automatic_color) == automatic_color ? 0 : *values.color);
#ifdef TYPELIOR_PAGED_PREVIEW
    const auto text_range = active_->editor().selection();
    if (text_range.first.position.paragraph != text_range.last.position.paragraph || text_range.first.position.byte_offset != text_range.last.position.byte_offset) case_menu_->activate();
    else case_menu_->deactivate();
#endif
    const auto bold_tip = presentation_.tr(values.bold ? "Bold for selected text or new typing" : "Mixed text bold; click to make selection bold");
    const auto italic_tip = presentation_.tr(values.italic ? "Italic for selected text or new typing" : "Mixed text italic; click to make selection italic");
    if (!bold_button_->tooltip() || std::string_view(bold_button_->tooltip()) != bold_tip) bold_button_->copy_tooltip(bold_tip.c_str());
    if (!italic_button_->tooltip() || std::string_view(italic_button_->tooltip()) != italic_tip) italic_button_->copy_tooltip(italic_tip.c_str());
    for (const auto& [widget, alignment] : alignment_buttons_) widget->value(values.alignment == alignment);
    if (values.count > 1) message += " | Selected paragraphs: " + std::to_string(values.count);
    if (!values.family || !values.size || !values.bold || !values.italic || !values.alignment || !values.style) message += " | Mixed formatting";
#ifdef TYPELIOR_PAGED_PREVIEW
    message += " | Zoom " + std::to_string(static_cast<int>(active_->zoom() * 100)) + "%";
#endif
    bool in_table = false;
#ifdef TYPELIOR_PAGED_PREVIEW
    in_table = find_story(*state, paragraph_story(*state, selected)).kind == StoryKind::table_cell;
    if (table_page_) ribbon_->available(*table_page_, in_table);
#endif
    for (const auto& [widget, command] : command_buttons_) {
        bool enabled = true;
        if (command == undo) enabled = document_->can_undo();
        if (command == redo) enabled = document_->can_redo();
        if (command == table_remove || command == row_above || command == row_below || command == column_left || command == column_right) enabled = in_table;
        if (command == table_insert) {
#ifdef TYPELIOR_PAGED_PREVIEW
            const auto range = active_->selection();
            enabled = range.first.position.paragraph == range.last.position.paragraph && range.first.position.byte_offset == range.last.position.byte_offset;
#endif
        }
        if (command == toggle_dark) static_cast<Fl_Button*>(widget)->value(dark_);
        if (enabled != bool(widget->active())) { if (enabled) widget->activate(); else widget->deactivate(); }
    }
    if (recovery_) {
        const auto revision = recovery_->saved_revision();
        message += revision && *revision == state->revision ? " | Recovered locally" : " | Saving recovery...";
        if (!recovery_->error().empty()) message += " | " + recovery_->error();
    }
    if (!recovery_note_.empty()) message += " | " + recovery_note_;
    status_->copy_label(message.c_str());
    status_->redraw();
}

// Notifications run after ranges and document are published. Allocation failure
// in the optional status text must not escape the engine's noexcept callback.
void Application::changed(void* context, const Change&) noexcept {
    try { static_cast<Application*>(context)->status(); }
    catch (...) { /* The committed document remains usable without a status refresh. */ }
}

// All entry points share transaction/undo authority; app callbacks own error UI.
void Application::execute(Command command) {
    try {
        if (command == toggle_ribbon) { ribbon_->collapsed(!ribbon_->collapsed()); return; }
        if (command == focus_ribbon) { Fl::focus(&ribbon_->tabs()); ribbon_->tabs().redraw(); return; }
        if (command == undo || command == redo) {
#ifdef TYPELIOR_PAGED_PREVIEW
            active_->editor().clear_typing_format();
            active_->editor().break_group();
#endif
            if (command == undo) document_->undo(); else document_->redo();
#ifdef TYPELIOR_PAGED_PREVIEW
            active_->focus_editor();
#endif
            return;
        }
#ifdef TYPELIOR_PAGED_PREVIEW
        if (command == zoom_in) { active_->zoom(std::min(4., active_->zoom() * 1.1)); active_->focus_editor(); return; }
        if (command == zoom_out) { active_->zoom(std::max(.25, active_->zoom() / 1.1)); active_->focus_editor(); return; }
        if (command == fit_width) { active_->fit_width(); active_->focus_editor(); return; }
        if (command == new_shared_window) { new_window(); return; }
        if (command == toggle_dark) { theme(!dark_); status(); return; }
        if (command == table_insert) {
            if (const auto dimensions = table_dimensions(presentation_, dark_)) insert_table(dimensions->first, dimensions->second);
            return;
        }
        if (command == table_remove) { active_->remove_table(); active_->focus_editor(); return; }
        if (command == row_above || command == row_below) { active_->insert_table_row(command == row_below); active_->focus_editor(); return; }
        if (command == column_left || command == column_right) { active_->insert_table_column(command == column_right); active_->focus_editor(); return; }
        if (command == copy) { active_->copy_selection(); return; }
        if (command == cut) { active_->cut_selection(); return; }
        if (command == paste) { active_->paste(); return; }
        if (command == all) { active_->select_all(); active_->focus_editor(); return; }
        active_->editor().break_group();
        const auto id = active_->selected_paragraph();
#else
        const auto id = left_->selected_paragraph();
#endif
        if (command == paragraph_settings) { paragraph_dialog(); return; }
        if (command == indent_less || command == indent_more) {
            typelior::change_indent(*document_, format_range(), command == indent_more ? 180 : -180);
#ifdef TYPELIOR_PAGED_PREVIEW
            active_->focus_editor();
#endif
            return;
        }
#ifdef TYPELIOR_PAGED_PREVIEW
        if (command == clear_font) { active_->editor().clear_character_formatting(); active_->focus_editor(); status(); return; }
        if (command == case_upper || command == case_lower || command == case_toggle) {
            active_->editor().change_case(command == case_upper ? CaseChange::upper : command == case_lower ? CaseChange::lower : CaseChange::toggle);
            active_->focus_editor(); status(); return;
        }
#endif
        if (command == underline || command == underline_none || command == underline_single || command == underline_double ||
            command == strike || command == superscript || command == subscript || command == font_ink || command == font_highlight) {
            const auto values = format_values(); typelior::ParagraphFormatPatch patch;
            if (command == underline) patch.underline = values.underline && *values.underline != TextLine::none ? TextLine::none : TextLine::single;
            if (command == underline_none) patch.underline = TextLine::none;
            if (command == underline_single) patch.underline = TextLine::single;
            if (command == underline_double) patch.underline = TextLine::double_line;
            if (command == strike) patch.strike = values.strike && *values.strike != TextLine::none ? TextLine::none : TextLine::single;
            if (command == superscript) patch.script = values.script == ScriptPosition::superscript ? ScriptPosition::normal : ScriptPosition::superscript;
            if (command == subscript) patch.script = values.script == ScriptPosition::subscript ? ScriptPosition::normal : ScriptPosition::subscript;
            if (command == font_ink) patch.color = last_ink_;
            if (command == font_highlight) patch.highlight = last_highlight_;
            formatting(patch); return;
        }
        const bool alignment = command == align_left || command == align_center || command == align_right || command == align_justify;
        if (command == bold || command == italic) {
            const auto values = format_values();
            typelior::ParagraphFormatPatch patch;
            if (command == bold) patch.bold = !values.bold.value_or(false);
            else patch.italic = !values.italic.value_or(false);
            formatting(patch); return;
        }
        if (command == larger || command == smaller) {
            auto size = format_values().size.value_or(220);
#ifdef TYPELIOR_PAGED_PREVIEW
            size = format_values().size.value_or(active_->editor().insertion_style().size);
#endif
            typelior::ParagraphFormatPatch patch;
            patch.size = static_cast<Twips>(std::clamp<std::int64_t>(std::int64_t(size) + (command == larger ? 20 : -20), 20, 4000));
            formatting(patch); return;
        }
        std::vector<ParagraphId> targets{id};
#ifdef TYPELIOR_PAGED_PREVIEW
        targets = typelior::paragraph_targets(document_->snapshot(), active_->selection());
#endif
        std::sort(targets.begin(), targets.end());
        document_->edit(command == append || command == prefix ? "Insert text" : "Paragraph formatting", [&](Edit& edit) {
            if (command == append) edit.append_paragraph(command_text_);
            else if (command == prefix) edit.insert({id, 0}, command_text_);
            else {
                for (const auto& p : document_->snapshot()->paragraphs) {
                    if (!std::binary_search(targets.begin(), targets.end(), p->id)) continue;
                    auto style = p->style;
                    if (command == align_left) style.layout.alignment = Alignment::left;
                    if (command == align_center) style.layout.alignment = Alignment::center;
                    if (command == align_right) style.layout.alignment = Alignment::right;
                    if (command == align_justify) style.layout.alignment = Alignment::justified;
                    if (alignment) style.layout_origin = StyleOrigin::direct;
                    edit.set_style(p->id, style);
                }
            }
        });
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->focus_editor();
#endif
    } catch (const std::exception& error) { report_error(error); }
}

// Close is the explicit durable boundary. Failed flush keeps the document open.
void Application::close() {
    if (recovery_) {
        try { recovery_->flush(); }
        catch (const std::exception& error) { report_error(error); return; }
    } else if (document_->can_undo() && fl_choice("Discard unsaved preview changes?", "Cancel", "Discard", nullptr) != 1) return;
    if (preferences_) {
        try { fltk_utils::save_window(window_,*preferences_,"main"); }
        catch (const std::exception& error) { report_error(error); return; }
    }
    window_.hide();
#ifdef TYPELIOR_PAGED_PREVIEW
    for (auto& extra : extra_windows_) extra.window->hide();
#endif
}

void Application::poll(void* context) {
    auto& app = *static_cast<Application*>(context);
    try { app.status(); } catch (...) { /* A status allocation does not stop recovery. */ }
    // This observes current state, so missed intervals require no catch-up work.
    Fl::add_timeout(.25, poll, context);
}

// The smoke path invokes actual UI callbacks, checks their published effects and
// closes automatically. It does not read/write documents or user preferences.
int Application::run(bool smoke, const char* capture) {
#ifdef TYPELIOR_TEST_CAPTURE
    std::optional<typelior_test::NativeEvents> events;
    if(smoke) events.emplace();
#endif
#ifndef TYPELIOR_TEST_CAPTURE
    (void)capture;
#endif
    const char* stage = "initial editing";
    auto enter_stage = [&](const char* value) {
        stage = value;
        if (smoke) std::cerr << "Smoke: " << stage << '\n';
    };
    try {
    window_.show();
    if (start_maximized_) window_.maximize();
    if (smoke) {
        const auto key=Fl::e_keysym;
        Fl::e_keysym=FL_Escape;
        smoke_event(FL_SHORTCUT,&window_);
        Fl::e_keysym=key;
        if (!window_.shown()) throw std::runtime_error("Escape closed the application window");
        const auto initial = document_->snapshot();
        execute(append);
        if (document_->snapshot()->paragraphs.size() != initial->paragraphs.size() + 1)
            throw std::runtime_error("Append command did not commit");
        execute(prefix);
        auto style_at = [&](ParagraphId id, std::size_t at) { return character_style_at(find_paragraph(*document_->snapshot(), id), at); };
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->editor().select({{{1, 0}}, {{1, find_paragraph(*document_->snapshot(), 1).text.size()}}});
        selection();
#endif
        bold_button_->do_callback();
        if (!style_at(1, 0).bold)
            throw std::runtime_error("Bold command did not commit");
        execute(undo);
        if (style_at(1, 0).bold)
            throw std::runtime_error("Undo did not restore formatting");
        execute(redo);
        if (!style_at(1, 0).bold)
            throw std::runtime_error("Redo did not restore formatting");
#ifdef TYPELIOR_PAGED_PREVIEW
        auto wait_layout = [&] {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while (!session_->result() && session_->error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.01);
            left_->refresh();
            const auto current = session_->result();
            if (!current || left_->layout() != current)
                throw std::runtime_error("Application current layout did not finish: " + session_->error());
        };
        wait_layout();
        if (!left_->layout() || left_->layout()->pages.size() < 2)
            throw std::runtime_error("Paginated preview did not publish shared current layout: " + session_->error());
        enter_stage("font action history");
        // Exercise real font-group callbacks, retaining the exact original
        // character spans after the corresponding four history reversals.
        left_->select({{{1,0}},{{1,3}}});
        const auto before_effects = find_paragraph(*document_->snapshot(),1).characters;
        const auto effects_revision=document_->snapshot()->revision;
        enter_stage("font underline"); underline_button_->do_callback();
        enter_stage("font strike"); strike_button_->do_callback();
        struct ColorProbe {
            const char* tile;
            bool cancel = false, invoked = false;
            std::string path, error;
            static void invoke(void* context) {
                auto& probe = *static_cast<ColorProbe*>(context); auto* popup = Fl::grab();
                if (!popup) { Fl::add_timeout(.01,invoke,context); return; }
                // Settle native popup show/focus messages before the test action,
                // regardless of whether an optional screenshot is requested.
                Fl::check();
                try {
                    fltk_colorchooser::Palette* palette = nullptr;
                    for (int i = 0; i < popup->children(); ++i) if (auto* p = dynamic_cast<fltk_colorchooser::Palette*>(popup->child(i))) palette = p;
                    if (!palette) throw std::runtime_error("Missing actual color palette");
#ifdef TYPELIOR_TEST_CAPTURE
                    if (!probe.path.empty()) {
                        Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h()));
                        if (!image || fl_write_png(probe.path.c_str(),image.get())) throw std::runtime_error("Cannot capture color palette");
                    }
#endif
                    probe.invoked = true;
                    if (!probe.cancel) {
                        Fl_Widget* tile = nullptr;
                        for (int i = 0; i < palette->children(); ++i) if (palette->child(i)->tooltip() && std::string_view(palette->child(i)->tooltip()) == probe.tile) tile = palette->child(i);
                        if (!tile) throw std::runtime_error("Color palette lacks requested swatch");
                        tile->do_callback(); return;
                    }
                } catch (const std::exception& error) { probe.error = error.what(); }
                const int old = Fl::e_keysym; Fl::e_keysym = FL_Escape; popup->handle(FL_KEYDOWN); Fl::e_keysym = old;
            }
        };
        auto choose_color = [&](fltk_colorchooser::Button& picker,const char* tile,const char* suffix,bool cancel = false) {
            ColorProbe probe{tile,cancel}; if (capture) probe.path = std::string(capture)+suffix;
            Fl::add_timeout(.01,ColorProbe::invoke,&probe); picker.open(); Fl::remove_timeout(ColorProbe::invoke,&probe);
            if (!probe.invoked || !probe.error.empty()) throw std::runtime_error("Actual color palette failed: "+probe.error);
        };
        enter_stage("font ink"); choose_color(*ink_choice_,"#C00000",".ink-palette.png");
        enter_stage("font highlight"); choose_color(*highlight_choice_,"#FFFF00",".highlight-palette.png"); wait_layout();
        const auto color_snapshot = document_->snapshot();
        theme(true);
        choose_color(*ink_choice_,nullptr,".ink-palette-dark.png",true);
        choose_color(*highlight_choice_,nullptr,".highlight-palette-dark.png",true);
        theme(false);
        if (document_->snapshot() != color_snapshot) throw std::runtime_error("Palette cancel/theme authored a color");
        const auto appearance = active_->editor().character_format();
        if (appearance.underline != TextLine::single || appearance.strike != TextLine::single ||
            appearance.color != std::uint32_t{0xc00000} || appearance.highlight != std::uint32_t{0xffff00})
            throw std::runtime_error("Font-group callbacks did not author the selected appearance");
        enter_stage("font superscript"); super_button_->do_callback(); wait_layout();
        if (active_->editor().character_format().script != ScriptPosition::superscript)
            throw std::runtime_error("Superscript callback did not reach canonical text");
        if(document_->snapshot()->revision!=effects_revision+5)
            throw std::runtime_error("Font-group callbacks committed an unexpected number of edits: "+
                std::to_string(document_->snapshot()->revision-effects_revision));
        enter_stage("font effect undo");
        for (int i = 0; i < 5; ++i) execute(undo);
        wait_layout();
        if (find_paragraph(*document_->snapshot(),1).characters != before_effects)
            throw std::runtime_error("Font-group appearance did not undo exactly");
        enter_stage("direct Font dialog");
        struct FontSettingsProbe { bool accept; bool invoked = false; const char* capture = nullptr; bool dark = false; };
        auto font_settings_action = [](void* context) {
            auto& probe = *static_cast<FontSettingsProbe*>(context); auto* modal = Fl::modal();
            if (!modal || !modal->label() || std::string_view(modal->label()) != "Font") return;
            auto* underline = dynamic_cast<Fl_Choice*>(font_control(*modal,"Underline"));
            auto* color = dynamic_cast<fltk_colorchooser::Button*>(font_control(*modal,"Text color"));
            if (!underline || !color || font_control(*modal,"Highlight")) throw std::runtime_error("Font tab color/underline composition is incorrect");
            underline->value(16); underline->do_callback();
            color->selected_color(0x0070c0); color->do_callback();
            auto* line_color = dynamic_cast<fltk_colorchooser::Button*>(font_control(*modal,"Underline color"));
            line_color->selected_color(0xc00000); line_color->do_callback();
            auto* shadow = dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,"Shadow"));
            shadow->state(Fl_Tristate_Check_Button::State::on); shadow->do_callback();
            for (auto names : {std::pair{"Strikethrough","Double strikethrough"},std::pair{"Superscript","Subscript"},
                               std::pair{"Emboss","Engrave"},std::pair{"Small caps","All caps"}}) {
                auto* first = dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,names.first));
                auto* second = dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,names.second));
                first->state(Fl_Tristate_Check_Button::State::on); first->do_callback();
                second->state(Fl_Tristate_Check_Button::State::on); second->do_callback();
                if (first->state() != Fl_Tristate_Check_Button::State::off) throw std::runtime_error("Font effects failed mutual exclusion");
            }
            auto* scale = dynamic_cast<Fl_Input_Choice*>(font_control(*modal,"Scale (%)"));
            auto* spacing = dynamic_cast<Fl_Choice*>(font_control(*modal,"Character spacing"));
            auto* spacing_by = dynamic_cast<Fl_Input*>(font_control(*modal,"Spacing amount (pt)"));
            auto* position = dynamic_cast<Fl_Choice*>(font_control(*modal,"Text position"));
            auto* position_by = dynamic_cast<Fl_Input*>(font_control(*modal,"Position amount (pt)"));
            auto* kerning = dynamic_cast<Fl_Choice*>(font_control(*modal,"Kerning policy"));
            auto* minimum = dynamic_cast<Fl_Input*>(font_control(*modal,"Kerning minimum (pt)"));
            if (!scale || !spacing || !spacing_by || !position || !position_by || !kerning || !minimum)
                throw std::runtime_error("Advanced Font controls are missing");
            auto* tabs = dynamic_cast<Fl_Tabs*>(scale->parent()->parent());
            if (!tabs) throw std::runtime_error("Advanced Font page is outside its native tabs");
            tabs->value(scale->parent());
            scale->value("95%"); scale->do_callback();
            spacing->value(2); spacing_by->value("0.6"); spacing_by->do_callback();
            position->value(2); position_by->value("2"); position_by->do_callback();
            kerning->value(3); minimum->value("12"); minimum->do_callback();
            bool preview = false;
            for (int i=0;i<scale->parent()->children();++i)
                if (auto* box=dynamic_cast<Fl_Box*>(scale->parent()->child(i)); box && box->image()) preview=true;
            if (!preview || !spacing_by->active() || !position_by->active() || !minimum->active())
                throw std::runtime_error("Advanced Font preview or enabled fields are incorrect");
#ifdef TYPELIOR_TEST_CAPTURE
            if (probe.capture) {
                Fl::check();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                const auto path=std::string(probe.capture)+(probe.dark ? ".font-advanced-dark.png" : ".font-advanced.png");
                if (!image || fl_write_png(path.c_str(),image.get())) throw std::runtime_error("Cannot capture Advanced Font page");
            }
#endif
            auto* action = font_control(*modal,probe.accept ? "OK" : "Cancel");
            probe.invoked = action != nullptr; if (action) action->do_callback();
        };
        const auto before_font_dialog = document_->snapshot();
        FontSettingsProbe cancel_font{false}; Fl::add_timeout(.02,font_settings_action,&cancel_font); font_dialog(); Fl::remove_timeout(font_settings_action,&cancel_font);
        if (!cancel_font.invoked || document_->snapshot() != before_font_dialog) throw std::runtime_error("Font dialog cancel authored changes");
        FontSettingsProbe accept_font{true,false,capture}; Fl::add_timeout(.02,font_settings_action,&accept_font); font_dialog(); Fl::remove_timeout(font_settings_action,&accept_font);
        const auto font_effects = active_->editor().character_format();
        if (!accept_font.invoked || font_effects.color != std::uint32_t{0x0070c0} || font_effects.underline_color != std::uint32_t{0xc00000} ||
            font_effects.underline != TextLine::wave || font_effects.strike != TextLine::double_line || font_effects.script != ScriptPosition::subscript ||
            font_effects.all_caps != true || font_effects.small_caps != false || font_effects.engrave != true || font_effects.emboss != false ||
            font_effects.scale_percent != 95 || font_effects.tracking != 12 || font_effects.baseline_raise != 40 ||
            font_effects.kerning != KerningMode::threshold || font_effects.kerning_minimum != 240)
            throw std::runtime_error("Font dialog did not apply selected character effects");
        execute(undo); wait_layout();
        theme(true);
        const auto before_dark_font=document_->snapshot();
        FontSettingsProbe dark_font{false,false,capture,true}; Fl::add_timeout(.02,font_settings_action,&dark_font); font_dialog(); Fl::remove_timeout(font_settings_action,&dark_font);
        theme(false);
        if (!dark_font.invoked || document_->snapshot()!=before_dark_font)
            throw std::runtime_error("Dark Advanced Font cancel changed document state");
        enter_stage("ribbon geometry");
        const auto ribbon_snapshot = document_->snapshot();
        const int expanded_top = left_->y();
        if (ribbon_->available(*table_page_)) throw std::runtime_error("Table context is shown outside a cell");
        execute(toggle_ribbon); execute(focus_ribbon);
        if (!ribbon_->collapsed() || left_->y() >= expanded_top || Fl::focus() != &ribbon_->tabs())
            throw std::runtime_error("Ribbon collapse/focus did not reach the actual workspace");
        execute(toggle_ribbon);
        if (left_->y() != expanded_top || document_->snapshot() != ribbon_snapshot)
            throw std::runtime_error("Ribbon geometry changed document state or failed to expand");
        enter_stage("paragraph formatting");
        const auto second = find_story(*document_->snapshot(), body_story).blocks[1].id;
        enter_stage("center selection");
        left_->select({{{1, 0}}, {{second, 5}}});
        alignment_buttons_[1].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::center ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::center)
            throw std::runtime_error("Center toolbar did not format all selected paragraphs");
        wait_layout();
        const auto& centered = left_->layout()->pages[0].lines[0];
        const auto& page = document_->snapshot()->page;
        const double expected_left = page.margin_left + (page.width - page.margin_left - page.margin_right - centered.width) / 2.;
        if (std::abs(centered.left - expected_left) > .01) throw std::runtime_error("Center command did not reach canonical geometry");
        // Reversed selection ending at paragraph start must exclude that paragraph.
        enter_stage("right selection");
        left_->select({{{second, 0}}, {{1, 0}}});
        alignment_buttons_[2].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::right ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::center)
            throw std::runtime_error("Alignment mishandled reversed paragraph-start boundary");
        enter_stage("alignment undo");
        execute(undo); execute(undo);
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::left ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::left)
            throw std::runtime_error("Multi-paragraph alignment did not undo atomically");
        enter_stage("justified selection");
        wait_layout(); left_->select({{{second, 5}}, {{1, 0}}});
        alignment_buttons_[3].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::justified ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::justified)
            throw std::runtime_error("Justify toolbar did not format all selected paragraphs");
        execute(undo); wait_layout(); left_->select({{{1, 0}}, {{1, 0}}});
        enter_stage("shared-window theme");
        const auto geometry = session_->result();
        const auto theme_snapshot = document_->snapshot();
        if (!geometry || geometry->document != theme_snapshot) throw std::runtime_error("Theme check requires current canonical geometry");
        new_window();
        if (extra_windows_.size() != 1 || extra_windows_[0].view->session() != session_)
            throw std::runtime_error("Secondary window did not share the document session");
        extra_windows_[0].view->refresh();
        if (extra_windows_[0].view->layout() != left_->layout()) throw std::runtime_error("Secondary window layout differs");
        theme(true);
        if (left_->selection_color() != fl_rgb_color(71, 116, 168)) throw std::runtime_error("Dark CSS selection accent did not reach the writer");
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            const auto path = std::string(capture) + ".dark.png";
            if (!image || fl_write_png(path.c_str(), image.get()) != 0) throw std::runtime_error("Cannot capture dark Typelior theme");
        }
#endif
        theme(false);
        if (left_->selection_color() != fl_rgb_color(0, 102, 204)) throw std::runtime_error("Light CSS selection accent did not reach the writer");
        auto* closing_view = extra_windows_[0].view;
        extra_windows_[0].window->do_callback();
        closing_view->do_callback(); // Simulate a queued notification before deferred deletion.
        if (active_ != left_) throw std::runtime_error("Closing window reactivated its deferred editor");
        Fl::check();
        if (!extra_windows_.empty()) throw std::runtime_error("Secondary window ownership was not released");
        if (session_->result() != geometry) {
            const auto current = session_->result();
            throw std::runtime_error("UI theme/layout identity changed: before=" + std::to_string(theme_snapshot->revision) +
                " document=" + std::to_string(document_->snapshot()->revision) +
                " layout=" + (current ? std::to_string(current->document->revision) : std::string("pending"))+" last edit="+document_->undo_label());
        }
        enter_stage("translation and font picker");
        presentation_.translator([](std::string_view id) {
            if (id == "Undo") return std::string("Ongedaan maken");
            if (id == "&Home") return std::string("&Start");
            if (id == "Heading 1") return std::string("Kop 1");
            return std::string(id);
        });
        retranslate();
        bool translated = false;
        for (const auto& [widget, id] : label_ids_)
            if (id == "Undo" && std::string_view(widget->label()) == "Ongedaan maken") translated = true;
        if (!translated) throw std::runtime_error("Runtime host translation did not refresh labels");
        if (std::string(ribbon_->selected()->label()) != "&Start") throw std::runtime_error("Ribbon tab translation did not refresh");
        if (std::string(style_buttons_[1].first->label()) != "Kop 1")
            throw std::runtime_error("Home style dropdown/gallery translation did not refresh");
        presentation_.translator({}); retranslate();
        const auto fonts = preview_fonts();
        const auto& actual = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        const auto& expected = fonts[1].faces[0]; // Real bold face, not synthetic bold.
        if (actual.bytes().size() != expected.bytes().size() ||
            !std::equal(actual.bytes().begin(), actual.bytes().end(), expected.bytes().begin()))
            throw std::runtime_error("Bold command did not reach canonical glyph font");
        left_->select({{{1, 0}}, {{second, 5}}});
        if (std::string_view(font_size_->value()) != "11") throw std::runtime_error("Home font size did not resolve the selection");
        struct FontPopupProbe {
            bool accept, invoked = false;
            std::string query, path, error;
            static void invoke(void* context) {
                auto& probe = *static_cast<FontPopupProbe*>(context); auto* popup = Fl::grab();
                if (!popup) { Fl::repeat_timeout(.02,invoke,context); return; }
                try {
                    Fl_Input* query = nullptr;
                    for (int i = 0; i < popup->children(); ++i) if (auto* field = dynamic_cast<Fl_Input*>(popup->child(i))) query = field;
                    if (!query) throw std::runtime_error("Font popup has no search field");
                    query->value(probe.query.c_str()); query->do_callback(); Fl::check();
                    // Hover a different visible row without changing the pending
                    // choice; cancel checks below retain snapshot/font identity.
                    Fl_Hold_Browser* list = nullptr;
                    for (int i = 0; i < popup->children(); ++i) if (auto* browser = dynamic_cast<Fl_Hold_Browser*>(popup->child(i))) list = browser;
                    if (list && list->size() > 2) {
                        int row = list->topline()+1; if (row == list->value()) ++row;
                        if (row <= list->size()) {
                            const auto selected = list->value();
                            const int x = list->x()+12, y = list->y()+17+(row-1)*34-list->vposition();
                            const int ox = Fl::e_x, oy = Fl::e_y, rx = Fl::e_x_root, ry = Fl::e_y_root;
                            Fl::e_x = x; Fl::e_y = y; Fl::e_x_root = popup->x_root()+x; Fl::e_y_root = popup->y_root()+y;
                            popup->handle(FL_MOVE); Fl::flush();
                            Fl::e_x = ox; Fl::e_y = oy; Fl::e_x_root = rx; Fl::e_y_root = ry;
                            if (list->value() != selected) throw std::runtime_error("Font hover changed pending choice");
                        }
                    }
#ifdef TYPELIOR_TEST_CAPTURE
                    if (!probe.path.empty()) {
                        std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h()));
                        if (!image || fl_write_png(probe.path.c_str(),image.get())) throw std::runtime_error("Cannot capture font chooser");
                    }
#endif
                    probe.invoked = true;
                } catch (const std::exception& error) { probe.error = error.what(); }
                const int saved = Fl::e_keysym; Fl::e_keysym = probe.accept && probe.error.empty() ? FL_Enter : FL_Escape;
                popup->handle(FL_KEYDOWN); Fl::e_keysym = saved;
            }
        };
        for (bool dark : {false,true}) {
            theme(dark); const auto before = document_->snapshot(); const auto generation = typelior::font_catalog().generation();
            FontPopupProbe probe{false}; if (capture) probe.path = std::string(capture)+(dark ? ".font-chooser-dark.png" : ".font-chooser.png");
            Fl::add_timeout(.02,FontPopupProbe::invoke,&probe); font_choice_->popup(); Fl::remove_timeout(FontPopupProbe::invoke,&probe);
            if (!probe.invoked || !probe.error.empty() || document_->snapshot() != before || typelior::font_catalog().generation() != generation)
                throw std::runtime_error("Font browsing/cancel changed document resources: "+probe.error);
        }
        theme(false);
        FontPopupProbe choose{true}; choose.query = "liberation sans";
        Fl::add_timeout(.02,FontPopupProbe::invoke,&choose); font_choice_->popup(); Fl::remove_timeout(FontPopupProbe::invoke,&choose); wait_layout();
        if (!choose.invoked || !choose.error.empty() || font_choice_->value() != 1) throw std::runtime_error("Font search did not commit actual Home control: "+choose.error);
        const auto& sans = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        if (style_at(second, 0).family != "Liberation Sans" ||
            sans.bytes().size() != fonts[5].faces[0].bytes().size() || !std::equal(sans.bytes().begin(), sans.bytes().end(), fonts[5].faces[0].bytes().begin()))
            throw std::runtime_error("Home font family did not reach all targets/exact Sans face");
        font_size_->value("14,5"); font_size_->set_changed(); font_size_->input()->do_callback(); wait_layout();
        if (style_at(1, 0).size != 290 || style_at(second, 0).size != 290 || std::string_view(font_size_->value()) != "14.5")
            throw std::runtime_error("Editable Home size did not commit/normalize decimal points");
        execute(undo); execute(undo); wait_layout();
        font_choice_->value(2); font_choice_->do_callback(); italic_button_->do_callback(); wait_layout();
        const auto& mono_bold_italic = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        if (mono_bold_italic.bytes().size() != fonts[11].faces[0].bytes().size() ||
            !std::equal(mono_bold_italic.bytes().begin(), mono_bold_italic.bytes().end(), fonts[11].faces[0].bytes().begin()))
            throw std::runtime_error("Home italic/font controls did not use the real Mono bold-italic face");
        execute(undo); execute(undo); wait_layout();
        left_->select({{{second, 0}}, {{second, 5}}});
        font_size_->value("18"); font_size_->set_changed(); font_size_->input()->do_callback(); wait_layout();
        left_->select({{{1, 0}}, {{second, 5}}}); selection();
        if (!std::string_view(font_size_->value()).empty()) throw std::runtime_error("Mixed Home font sizes showed a misleading single value");
        execute(undo); wait_layout();
        // The two targets differ in bold. Mixed state must not look uniformly bold.
        if (bold_button_->value() || bold_button_->tooltip() == nullptr || std::string_view(bold_button_->tooltip()).find("Mixed") == std::string_view::npos)
            throw std::runtime_error("Home did not expose mixed bold selection");
        bold_button_->do_callback();
        if (!style_at(1, 0).bold || !style_at(second, 0).bold || style_at(second, 5).bold)
            throw std::runtime_error("Mixed bold did not apply uniformly to touched paragraphs");
        execute(undo); wait_layout();
        const auto before_word = document_->snapshot();
        left_->select({{{1, 0}}, {{1, 3}}}); selection();
        bold_button_->do_callback(); wait_layout();
        left_->select({{{1, 1}}, {{1, 2}}}); selection();
        italic_button_->do_callback(); wait_layout();
        if (style_at(1, 0).bold || !style_at(1, 1).italic || style_at(1, 2).italic || !style_at(1, 3).bold ||
            find_paragraph(*document_->snapshot(), 1).text != find_paragraph(*before_word, 1).text || left_->layout()->pages[0].lines[0].runs.size() < 3)
            throw std::runtime_error("Actual word/letter controls changed neighbors or failed to shape mixed runs");
        execute(undo); execute(undo); wait_layout();
        if (find_paragraph(*document_->snapshot(), 1).characters != find_paragraph(*before_word, 1).characters)
            throw std::runtime_error("Word/letter formatting did not undo exactly");
        left_->select({{{1, 0}}, {{second, 5}}}); selection();
        enter_stage("style gallery");
        style_buttons_[1].first->do_callback(); wait_layout();
        if (find_paragraph(*document_->snapshot(), 1).style.name != "Heading 1" ||
            find_paragraph(*document_->snapshot(), second).style.character.size != 400 || !style_buttons_[1].first->value())
            throw std::runtime_error("Home style gallery did not apply a complete named preset");
        execute(undo); wait_layout();
        // Expanded styles reuse all six preview items and the canonical command.
        struct StylePopupProbe { Application* app; bool apply; bool observed = false; const char* capture; bool dark; };
        auto style_popup_action = [](void* context) {
            auto& probe = *static_cast<StylePopupProbe*>(context);
            auto* panel = Fl::modal();
            if (!panel) return;
            probe.observed = probe.app->style_buttons_.size() == 6;
            for (const auto& [item, preset] : probe.app->style_buttons_) probe.observed = probe.observed && panel->contains(item);
#ifdef TYPELIOR_TEST_CAPTURE
            if (probe.capture) {
                Fl::check();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(panel, 0, 0, panel->w(), panel->h()));
                const auto path = std::string(probe.capture) + (probe.dark ? ".styles-popup-dark.png" : ".styles-popup.png");
                if (!image || fl_write_png(path.c_str(), image.get()) != 0) probe.observed = false;
            }
#endif
            const int key = Fl::e_keysym, state = Fl::e_state;
            Fl::e_state = 0;
            if (probe.apply) {
                auto* quote = probe.app->style_buttons_.back().first;
                quote->take_focus(); Fl::e_keysym = FL_Enter; quote->handle(FL_KEYDOWN);
            } else {
                Fl::e_keysym = FL_Escape; smoke_event(FL_SHORTCUT, panel);
            }
            Fl::e_keysym = key; Fl::e_state = state;
        };
        for (bool dark : {false, true}) {
            if (dark) theme(true);
            const auto original = document_->snapshot();
            StylePopupProbe probe{this, false, false, capture, dark};
            Fl::add_timeout(.02, style_popup_action, &probe);
            style_gallery_->expander().do_callback();
            Fl::remove_timeout(style_popup_action, &probe);
            if (!probe.observed || document_->snapshot() != original) throw std::runtime_error("Style grid cancel changed document or lost its items");
            if (dark) theme(false);
        }
        StylePopupProbe style_apply{this, true, false, nullptr, false};
        Fl::add_timeout(.02, style_popup_action, &style_apply);
        style_gallery_->expander().do_callback();
        Fl::remove_timeout(style_popup_action, &style_apply);
        if (!style_apply.observed || find_paragraph(*document_->snapshot(), 1).style.name != "Quote")
            throw std::runtime_error("Expanded style grid did not apply Quote");
        execute(undo); wait_layout();
        left_->select({{{1, 0}}, {{1, 0}}});
        font_size_->value("19"); font_size_->set_changed(); Fl::focus(font_size_->input());
        const auto before_input = document_->snapshot(); status();
        if (std::string_view(font_size_->value()) != "19" || document_->snapshot() != before_input)
            throw std::runtime_error("Status polling replaced uncommitted font input");
        font_size_->clear_changed(); active_->focus_editor(); status();
        enter_stage("paragraph dialog");
        struct DialogProbe { bool cancel; bool triggered = false; Fl_Timeout_Handler retry = nullptr; const char* capture = nullptr; bool dark = false; };
        auto dialog_action = [](void* context) {
            auto& probe = *static_cast<DialogProbe*>(context);
            auto* modal = Fl::modal();
            if (!modal || !modal->label() || std::string_view(modal->label()) != "Paragraph formatting") {
                Fl::add_timeout(.01,probe.retry,context); return;
            }
            const char* labels[]{"Before (pt)","After (pt)","Left (pt)","Right (pt)","First line (pt)"};
            const char* entered[]{"12","6","9","0","9"};
            for(int i=0;i<5;++i) {
                auto* input=dynamic_cast<Fl_Input*>(font_control(*modal,labels[i]));
                if(!input) throw std::runtime_error("Shared Paragraph field is missing");
                input->value(entered[i]);
            }
            auto* special=dynamic_cast<Fl_Choice*>(font_control(*modal,"First line mode"));
            special->value(3); special->do_callback();
            auto* page_break=dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,"Page break before"));
            page_break->state(Fl_Tristate_Check_Button::State::on); page_break->do_callback();
            // A nested Tabs OK stays private until the containing Paragraph OK.
            struct TabProbe { bool invoked=false; } tabs;
            auto tab_action=[](void* context) {
                auto& tabs=*static_cast<TabProbe*>(context); auto* child=Fl::modal();
                if(!child || !child->label() || std::string_view(child->label())!="Tabs") return;
                auto* keep=dynamic_cast<Fl_Check_Button*>(font_control(*child,"Keep existing tab stops"));
                keep->value(0); keep->do_callback(); font_control(*child,"Clear all")->do_callback();
                auto* position=dynamic_cast<Fl_Input*>(font_control(*child,"Position (pt)"));
                for(auto* value : {"36","72"}) { position->value(value); font_control(*child,"Set")->do_callback(); }
                tabs.invoked=true; font_control(*child,"OK")->do_callback();
            };
            Fl::add_timeout(.01,tab_action,&tabs); font_control(*modal,"Tabs...")->do_callback(); Fl::remove_timeout(tab_action,&tabs);
            if(!tabs.invoked) throw std::runtime_error("Paragraph did not compose the native Tabs editor");
#ifdef TYPELIOR_TEST_CAPTURE
            if(probe.capture) {
                Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                const auto path=std::string(probe.capture)+(probe.dark ? ".paragraph-dark.png" : ".paragraph.png");
                if(!image || fl_write_png(path.c_str(),image.get())) throw std::runtime_error("Cannot capture shared Paragraph editor");
            }
#endif
            auto* action=font_control(*modal,probe.cancel ? "Cancel" : "OK");
            if(action) { probe.triggered=true; action->do_callback(); }
        };
        for (int mode : {0,1,2}) {
            const bool cancel=mode!=1; theme(mode==2);
            const auto original = document_->snapshot();
            DialogProbe probe{cancel,false,dialog_action,capture,mode==2}; Fl::add_timeout(.01, dialog_action, &probe);
            paragraph_dialog(); Fl::remove_timeout(dialog_action, &probe);
            if (!probe.triggered) throw std::runtime_error("Actual paragraph dialog was not exercised");
            if (cancel && document_->snapshot() != original) throw std::runtime_error("Paragraph dialog cancel authored changes");
            if (!cancel) {
                const auto& applied = find_paragraph(*document_->snapshot(), 1).style.layout;
                if (applied.space_before != 240 || applied.space_after != 120 || applied.left_indent != 180 || applied.first_line_indent != -180 ||
                    !applied.page_break_before || applied.tabs!=std::vector<Twips>{720,1440})
                    throw std::runtime_error("Paragraph dialog did not apply authored point values");
                execute(undo); wait_layout();
            }
        }
        theme(false);
        // Real manager controls: private cancel, create/apply, rename and reversible deletion.
        enter_stage("style manager");
        struct StyleManagerProbe { int mode; bool invoked = false; const char* capture; bool dark = false; };
        auto manager_action = [](void* context) {
            auto& probe = *static_cast<StyleManagerProbe*>(context);
            auto* modal = Fl::modal();
            if (!modal || !modal->label() || std::string_view(modal->label()) != "Modify style") return;
            auto control = [&](const char* label) -> Fl_Widget* {
                for (int i = 0; i < modal->children(); ++i) if ((modal->child(i)->label() && std::string_view(modal->child(i)->label()) == label) || (modal->child(i)->tooltip() && std::string_view(modal->child(i)->tooltip()) == label)) return modal->child(i);
                return nullptr;
            };
            if (probe.mode <= 1) control("New")->do_callback();
            if (probe.mode != 3) {
                dynamic_cast<Fl_Input*>(control("Name"))->value(probe.mode == 2 ? "Renamed managed" : "Smoke managed");
                auto* format = dynamic_cast<Fl_Menu_Button*>(control("Format"));
                struct ChildProbe { int page, mode; bool cancel, verify_empty, invoked = false; const char* capture; bool dark; };
                auto child_action = [](void* context) {
                    auto& child = *static_cast<ChildProbe*>(context);
                    auto* modal = Fl::modal();
                    const char* titles[]{"Style font", "Style paragraph", "Style tabs"};
                    if (!modal || !modal->label() || std::string_view(modal->label()) != titles[child.page]) { if (modal) modal->do_callback(); return; }
                    auto field = [&](const char* label) { return font_control(*modal,label); };
                    child.invoked = true;
                    if (child.page == 0) {
                        auto* font = dynamic_cast<Fl_Font_Chooser*>(field("Font family"));
                        if (!font || !font->expanded()) throw std::runtime_error("Font dialog has no expanded family list");
                        auto* size = dynamic_cast<Fl_Input*>(field("Size (pt)"));
                        auto* faces = dynamic_cast<Fl_Hold_Browser*>(field("Font style"));
                        auto* sizes = dynamic_cast<Fl_Hold_Browser*>(field("Point sizes"));
                        if (!size || !faces || !sizes || sizes->size() != 14) throw std::runtime_error("Font dialog native lists are missing");
                        if (child.verify_empty && (font->value() != 0 || std::string_view(size->value()) != "" || faces->value() != 0)) child.invoked = false;
                        sizes->value(8); sizes->do_callback();
                        if (std::string_view(size->value()) != "18") throw std::runtime_error("Point list did not update its editable field");
                        font->value(2); size->value(child.cancel ? "31" : child.mode == 2 ? "19" : "18,0");
                        faces->value(3); faces->do_callback(); size->do_callback();
                    } else if (child.page == 1) {
                        if(child.verify_empty && (std::string_view(dynamic_cast<Fl_Input*>(field("Before (pt)"))->value())!="" ||
                            std::string_view(dynamic_cast<Fl_Input*>(field("After (pt)"))->value())!=""))
                            throw std::runtime_error("Cancelled child Paragraph changed its parent draft");
                        dynamic_cast<Fl_Choice*>(field("Alignment"))->value(2);
                        dynamic_cast<Fl_Input*>(field("Before (pt)"))->value("12");
                        dynamic_cast<Fl_Input*>(field("After (pt)"))->value("6");
                        field("After (pt)")->do_callback();
                        dynamic_cast<Fl_Tristate_Check_Button*>(field("Page break before"))->state(Fl_Tristate_Check_Button::State::mixed);
                    } else {
                        auto* inherit = dynamic_cast<Fl_Check_Button*>(field("Use tabs from base style")); inherit->value(0); inherit->do_callback();
                        field("Clear all")->do_callback();
                        auto* position = dynamic_cast<Fl_Input*>(field("Position (pt)")); position->value("36"); field("Set")->do_callback();
                        position->value("72"); field("Set")->do_callback();
                        Fl_Hold_Browser* list = nullptr;
                        for (int i = 0; i < modal->children(); ++i) if (auto* browser = dynamic_cast<Fl_Hold_Browser*>(modal->child(i))) list = browser;
                        if (!list || list->size() != 2) child.invoked = false;
                        else { list->value(2); field("Delete")->do_callback(); if (list->size() != 1) child.invoked = false; }
                        position->value("72"); field("Set")->do_callback();
                    }
#ifdef TYPELIOR_TEST_CAPTURE
                    if (child.capture && !child.cancel) {
                        Fl::check();
                        std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal, 0, 0, modal->w(), modal->h()));
                        const char* suffix[]{".style-font", ".style-paragraph", ".style-tabs"};
                        const auto path = std::string(child.capture) + suffix[child.page] + (child.dark ? "-dark.png" : ".png");
                        if (!image || fl_write_png(path.c_str(), image.get()) != 0) child.invoked = false;
                    }
#endif
                    field(child.cancel ? "Cancel" : "OK")->do_callback();
                };
                auto open = [&](int page, bool cancel, bool verify) {
                    ChildProbe child{page, probe.mode, cancel, verify, false, probe.mode == 0 ? probe.capture : nullptr, probe.dark};
                    Fl::add_timeout(.02, child_action, &child); format->menu()[page].do_callback(format); Fl::remove_timeout(child_action, &child);
                    return child.invoked;
                };
                if (probe.mode <= 1 && !open(0, true, false)) { modal->do_callback(); return; }
                if (!open(0, false, probe.mode <= 1)) { modal->do_callback(); return; }
                if (probe.mode <= 1 && (!open(1,true,false) || !open(1,false,true) || !open(2,false,false))) { modal->do_callback(); return; }
                auto* direct_size = dynamic_cast<Fl_Input_Choice*>(control("Size (pt)"));
                if (!direct_size || !direct_size->menu() || !direct_size->menu()[0].text) throw std::runtime_error("Style size has no native dropdown");
                direct_size->value(probe.mode == 2 ? "20" : "18"); direct_size->do_callback();

            }
#ifdef TYPELIOR_TEST_CAPTURE
            if (probe.capture && probe.mode == 0) {
                Fl::check();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal, 0, 0, modal->w(), modal->h()));
                const auto path = std::string(probe.capture) + (probe.dark ? ".style-manager-dark.png" : ".style-manager.png");
                if (!image || fl_write_png(path.c_str(), image.get()) != 0) { modal->do_callback(); return; }
            }
#endif
            auto* action = control(probe.mode == 0 ? "Cancel" : probe.mode == 1 ? "OK" : probe.mode == 2 ? "OK" : "Delete");
            probe.invoked = action != nullptr;
            if (action) action->do_callback(); else modal->do_callback();
        };
        for (bool dark : {false, true}) {
            theme(dark); const auto before = document_->snapshot();
            StyleManagerProbe probe{0, false, capture, dark};
            Fl::add_timeout(.02, manager_action, &probe); manage_styles(); Fl::remove_timeout(manager_action, &probe);
            if (!probe.invoked || document_->snapshot() != before) throw std::runtime_error("Style manager cancel authored a definition");
        }
        theme(false);
        const auto before_manager = document_->snapshot();
        auto run_manager = [&](int mode) {
            StyleManagerProbe probe{mode, false, nullptr}; Fl::add_timeout(.02, manager_action, &probe);
            manage_styles(); Fl::remove_timeout(manager_action, &probe);
            if (!probe.invoked) throw std::runtime_error("Style manager action did not run");
            wait_layout();
        };
        run_manager(1);
        const auto managed = find_paragraph(*document_->snapshot(), 1).style_definition;
        if (!managed || find_named_style(*document_->snapshot(), managed).name != "Smoke managed" || style_at(1, 0).size != 360)
            throw std::runtime_error("Style manager did not create/apply an actual definition");
        run_manager(2);
        const auto& managed_definition = find_named_style(*document_->snapshot(), managed);
        if (find_paragraph(*document_->snapshot(), 1).style.name != "Renamed managed" || style_at(1, 0).size != 400 ||
            managed_definition.character.bold != true || managed_definition.character.italic != false ||
            managed_definition.layout.tabs != std::optional<std::vector<Twips>>{{720, 1440}} ||
            find_paragraph(*document_->snapshot(), 1).style.layout.space_before != 240)
            throw std::runtime_error("Style subdialogs lost inheritance or another property group");
        execute(undo); wait_layout();
        run_manager(3);
        if (find_paragraph(*document_->snapshot(), 1).style_definition || style_at(1, 0).size != 360)
            throw std::runtime_error("Style deletion changed resolved appearance");
        execute(undo); execute(undo); wait_layout();
        if (document_->snapshot()->styles != before_manager->styles || find_paragraph(*document_->snapshot(), 1).style != find_paragraph(*before_manager, 1).style)
            throw std::runtime_error("Style manager operations did not undo exactly");
        // The compact group must expose the same real controls and document path.
        enter_stage("compact Font panel");
        auto* font_group = dynamic_cast<fltk_ribbon::Group*>(font_choice_->parent()->parent()->parent());
        auto* home = ribbon_->selected();
        window_.resize(window_.x(), window_.y(), 600, 800); ribbon_->layout(); Fl::check();
        if (!font_group || !home->compact(*font_group)) throw std::runtime_error("Small Home did not compact Font");
        struct FontPanelProbe { Application* app; bool invoked = false; const char* capture; };
        FontPanelProbe font_probe{this, false, capture};
        auto panel_action = [](void* context) {
            auto& probe = *static_cast<FontPanelProbe*>(context);
            auto* modal = Fl::modal();
            if (!modal) return;
            if (modal->contains(probe.app->font_choice_)) {
                probe.app->font_choice_->value(1);
                probe.app->font_choice_->do_callback();
                probe.invoked = true;
#ifdef TYPELIOR_TEST_CAPTURE
                if (probe.capture) {
                    Fl::check();
                    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal, 0, 0, modal->w(), modal->h()));
                    if (!image || fl_write_png((std::string(probe.capture) + ".font-panel.png").c_str(), image.get()) != 0)
                        probe.invoked = false;
                }
#endif
            }
            modal->do_callback();
        };
        Fl::add_timeout(.02, panel_action, &font_probe);
        home->open(*font_group);
        Fl::remove_timeout(panel_action, &font_probe);
        if (!font_probe.invoked || active_->editor().character_format().family != "Liberation Sans")
            throw std::runtime_error("Compact Font panel did not set view-local typing attributes");
        active_->insert_text("probe"); wait_layout();
        if (style_at(1, 0).family != "Liberation Sans") throw std::runtime_error("Typed font did not reach canonical character spans");
        execute(undo); wait_layout();
        window_.resize(window_.x(), window_.y(), 1100, 800); ribbon_->layout(); Fl::check();
        if (home->compact(*font_group) || !font_choice_->visible_r()) throw std::runtime_error("Wide Home did not restore Font");
        execute(indent_more);
        if (find_paragraph(*document_->snapshot(), 1).style.layout.left_indent != 180) throw std::runtime_error("Home indent did not apply");
        execute(undo); wait_layout();
        enter_stage("table editing");
        const auto end = find_paragraph(*document_->snapshot(), 1).text.size();
        left_->select({{{1, end}}, {{1, end}}}); insert_table(2, 2);
        const auto table_id = document_->snapshot()->tables.back().id;
        const auto cell_stories = find_table(*document_->snapshot(), table_id).cells;
        for (const auto* text : {"Name", "Value", "Alpha", "123"}) {
            active_->insert_text(text);
            if (std::string_view(text) != "123") active_->editor().move_cell(1);
        }
        execute(align_center); wait_layout();
        if (left_->layout()->pages[0].cells.size() != 4 ||
            paragraph_story(*document_->snapshot(), active_->selected_paragraph()) != cell_stories.back())
            throw std::runtime_error("App table insertion/cell editing did not reach canonical geometry");
        if (!ribbon_->available(*table_page_)) throw std::runtime_error("Cell selection did not expose table tools");
        auto* home_page = ribbon_->selected();
        ribbon_->select(*table_page_);
        const auto original_cell = active_->selected_paragraph();
        for (const auto command : {row_above, row_below, column_left, column_right}) {
            for (const auto& [widget, action] : command_buttons_) if (action == command) widget->do_callback();
            const auto grown = find_table(*document_->snapshot(), table_id);
            const bool row = command == row_above || command == row_below;
            if (grown.rows != (row ? 3u : 2u) || grown.columns != (row ? 2u : 3u))
                throw std::runtime_error("Ribbon row/column command did not grow the table");
            active_->insert_text("new cell"); execute(undo); execute(undo); wait_layout();
            if (active_->selected_paragraph() != original_cell || left_->layout()->pages[0].cells.size() != 4)
                throw std::runtime_error("Ribbon row/column undo lost original caret or geometry");
        }
        enter_stage("nested table editing");
        insert_table(1, 2); active_->insert_text("Inner table"); wait_layout();
        if (document_->snapshot()->tables.size() != 2 || left_->layout()->pages[0].cells.size() != 6)
            throw std::runtime_error("App nested table did not reach canonical geometry");
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png((std::string(capture) + ".nested.png").c_str(), image.get()) != 0)
                throw std::runtime_error("Cannot capture nested table workspace");
        }
#endif
        execute(table_remove);
        if (document_->snapshot()->tables.size() != 1) throw std::runtime_error("Nested deletion removed the outer table");
        execute(undo); execute(undo); execute(undo); wait_layout();
        if (document_->snapshot()->tables.size() != 1 || active_->selected_paragraph() != original_cell)
            throw std::runtime_error("Nested table history escaped the parent cell");
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png((std::string(capture) + ".table-tools.png").c_str(), image.get()) != 0)
                throw std::runtime_error("Cannot capture contextual table tools");
        }
#endif
        for (const auto& [widget, command] : command_buttons_) if (command == table_remove) widget->do_callback();
        wait_layout();
        if (!document_->snapshot()->tables.empty()) throw std::runtime_error("App table removal did not commit");
        if (ribbon_->available(*table_page_) || ribbon_->selected() == table_page_) throw std::runtime_error("Table deletion left a stale context tab");
        execute(undo);
        const auto undo_caret = active_->selected_paragraph();
        wait_layout();
        if (document_->snapshot()->tables.empty() || find_paragraph(*document_->snapshot(), active_->selected_paragraph()).text != "123")
            throw std::runtime_error("App table undo lost cell text/caret: " + std::to_string(active_->selected_paragraph()) +
                " immediate=" + std::to_string(undo_caret) + " text=" + find_paragraph(*document_->snapshot(), active_->selected_paragraph()).text);
        ribbon_->select(*home_page);
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            window_.size(600, 500); Fl::check();
            home_page->reveal(*alignment_buttons_.back().first); Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png((std::string(capture) + ".narrow.png").c_str(), image.get()) != 0)
                throw std::runtime_error("Cannot capture narrow ribbon workspace");
            window_.size(1100, 800); Fl::check();
            // Exercise actual Home callbacks for a readable synthetic style sample.
            left_->select({{{1, 0}}, {{1, 0}}}); style_buttons_[2].first->do_callback(); wait_layout();
            left_->select({{{second, 0}}, {{second, 0}}}); style_buttons_[1].first->do_callback(); wait_layout();
            const auto sample = find_story(*document_->snapshot(), body_story).blocks[4].id;
            left_->select({{{sample, 0}}, {{sample, find_paragraph(*document_->snapshot(), sample).text.size()}}}); font_choice_->value(2); font_choice_->do_callback();
            font_size_->value("11.5"); font_size_->set_changed(); font_size_->input()->do_callback();
            wait_layout();
            const auto sample_state = document_->snapshot();
            for (const auto& p : sample_state->paragraphs) if (p->text.starts_with("Unicode:")) {
                const auto first = p->text.find("caf\xC3\xA9");
                if (first == std::string::npos) break;
                left_->select({{{p->id, first}}, {{p->id, first + 5}}});
                font_choice_->value(1); font_choice_->do_callback();
                bold_button_->do_callback(); italic_button_->do_callback(); wait_layout(); Fl::check();
                std::unique_ptr<Fl_RGB_Image> selected(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
                if (!selected || fl_write_png((std::string(capture) + ".characters.png").c_str(), selected.get()) != 0)
                    throw std::runtime_error("Cannot capture selected-word formatting");
                break;
            }
            left_->select({{{1, 0}}, {{1, 0}}}); selection();
            if (font_choice_->value() != 1 || std::string_view(font_size_->value()) != "28" || !style_buttons_[2].first->value())
                throw std::runtime_error("Home state differs from the captured title caret");
            turjan::PageRenderer renderer; renderer.write_pdf(*left_->layout(), std::string(capture) + ".pdf");
            theme(true); Fl::check();
            std::unique_ptr<Fl_RGB_Image> dark_image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!dark_image || fl_write_png((std::string(capture) + ".styled-dark.png").c_str(), dark_image.get()) != 0)
                throw std::runtime_error("Cannot capture styled dark Home workspace");
            theme(false); Fl::check();
        }
#endif
#endif
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png(capture, image.get()) != 0)
                throw std::runtime_error("Cannot capture Typelior preview");
        }
#endif
#ifdef TYPELIOR_PAGED_PREVIEW
        if (typelior::font_families().size() > 3) {
            const auto& families = typelior::font_families();
            auto chosen = std::find(families.begin(), families.end(), "Arial");
            if (chosen == families.end()) throw std::runtime_error("OS font UI probe requires Arial");
            active_ = left_; active_->editor().select({{{1,0}},{{1,find_paragraph(*document_->snapshot(),1).text.size()}}});
            typelior::ParagraphFormatPatch normal; normal.bold = false; normal.italic = false; formatting(normal);
            font_choice_->value(static_cast<int>(chosen - families.begin())); font_choice_->do_callback(); wait_layout();
            const auto& run = left_->layout()->pages[0].lines.front().runs.front();
            bool matched = false;
            for (const auto& binding : typelior::font_catalog().bindings()) if (binding.family == "Arial" && !binding.bold && !binding.italic)
                matched = run.shaped.face.bytes().data() == binding.faces.front().bytes().data();
            if (!matched || style_at(1,0).family != "Arial") throw std::runtime_error("OS font choice did not reach actual document glyphs");
#ifdef TYPELIOR_TEST_CAPTURE
            if (capture) {
                Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
                if (!image || fl_write_png((std::string(capture) + ".system-font.png").c_str(), image.get())) throw std::runtime_error("Cannot capture OS font UI");
                PageRenderer renderer; renderer.write_pdf(*left_->layout(), std::string(capture) + ".system-font.pdf");
            }
#endif
            const auto century = std::find(families.begin(), families.end(), "Century");
            if (century != families.end()) {
                // Reproduce switching family while Bold is already active.
                bold_button_->do_callback();
                font_choice_->value(static_cast<int>(century - families.begin())); font_choice_->do_callback();
                italic_button_->do_callback(); wait_layout();
                const auto& face = left_->layout()->pages[0].lines.front().runs.front().shaped.face;
                if (style_at(1,0).family != "Century" || !style_at(1,0).bold || !style_at(1,0).italic)
                    throw std::runtime_error("Century bold/italic controls did not author requested styles");
                bool exact = false;
                for (const auto& binding : typelior::font_catalog().bindings()) if (binding.family == "Century" && binding.bold && binding.italic)
                    exact = face.bytes().data() == binding.faces.front().bytes().data();
                if (!exact) throw std::runtime_error("Century controls lost the resolved font instance");
#ifdef TYPELIOR_TEST_CAPTURE
                if (capture) {
                    Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
                    if (!image || fl_write_png((std::string(capture) + ".synthetic-font.png").c_str(), image.get())) throw std::runtime_error("Cannot capture Century fallback UI");
                    PageRenderer renderer; renderer.write_pdf(*left_->layout(), std::string(capture) + ".synthetic-font.pdf");
                }
#endif
            }
        }
#endif
#ifdef TYPELIOR_PAGED_PREVIEW
        enter_stage("styles pane");
        {
            using Action = typelior::StyleCommand;
            auto require_pane = [](bool condition,const char* message) { if (!condition) throw std::runtime_error(message); };
            const auto before_open = document_->snapshot();
            const auto fonts_before = typelior::font_catalog().generation();
            show_styles(); Fl::check();
            require_pane(style_dock_->is_open() && !style_dock_->is_floating() && style_dock_->content().visible_r(),"Styles launcher did not open the docked pane");
            style_pane_->previews(true); Fl::check();
            auto capture_pane = [&](const char* suffix,Fl_Window& target) {
#ifdef TYPELIOR_TEST_CAPTURE
                if (capture) {
                    Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&target,0,0,target.w(),target.h()));
                    require_pane(image && !fl_write_png((std::string(capture)+suffix).c_str(),image.get()),"Cannot capture synthetic styles pane");
                }
#else
                (void)suffix; (void)target;
#endif
            };
            capture_pane(".styles-docked.png",window_);
            dock_host_->float_panel(*style_dock_,140,180); style_pane_->layout(); Fl::check();
            require_pane(style_dock_->is_floating() && style_dock_->window() != &window_,"Styles pane did not float");
            capture_pane(".styles-floating.png",*style_dock_->window());
            theme(true); Fl::check(); capture_pane(".styles-dark.png",*style_dock_->window());
            theme(false); dock_host_->dock(*style_dock_,fltk_dock::Side::Right); Fl::check();
            require_pane(document_->snapshot() == before_open && typelior::font_catalog().generation() == fonts_before,
                         "Browsing, previewing or docking styles changed the document/font generation");
            style_pane_->previews(false);
            // Cancel an actual native context menu; right-click must not apply.
            bool canceled_menu = false;
            auto escape_menu = [](void* p) {
                auto* menu = Fl::grab(); if (!menu) return;
                *static_cast<bool*>(p) = true; const auto old = Fl::e_keysym;
                Fl::e_keysym = FL_Escape; smoke_event(FL_KEYDOWN,menu); Fl::e_keysym = old;
            };
            Fl::add_timeout(.02,escape_menu,&canceled_menu);
            const bool picked = style_pane_->menu(*style_buttons_.front().first,typelior::preset_definition(typelior::ParagraphPreset::normal).key);
            Fl::remove_timeout(escape_menu,&canceled_menu);
            require_pane(canceled_menu,"The style context menu did not enter the native menu loop");
            require_pane(!picked,"Escape selected a style context command");
            require_pane(document_->snapshot() == before_open,"Canceling the style context menu authored a change");
            StyleId fixture = 0; ParagraphId following = 0;
            document_->edit("Pane fixture",[&](Edit& edit) {
                NamedStyle style; style.key = "pane-fixture"; style.name = "Pane fixture";
                style.character.family = "Liberation Serif"; style.character.size = 240;
                fixture = edit.add_named_style(style);
                following = edit.append_paragraph("Second use of the pane style."); edit.apply_named_style(following,fixture);
            });
            wait_layout();
            active_ = left_; active_->select({{{1,0}},{{1,0}}}); selection();
            queue_style(Action::apply,"pane-fixture"); Fl::check();
            require_pane(find_paragraph(*document_->snapshot(),1).style_definition == fixture,"Queued pane Apply did not use the stable style key");
            wait_layout();
            const auto before_gallery = document_->snapshot();
            style_action(Action::gallery,"pane-fixture");
            auto* custom = gallery_item("pane-fixture");
            require_pane(custom && style_gallery_->visible(*custom),"Custom style was not added to the real ribbon gallery");
            style_action(Action::gallery,"pane-fixture");
            require_pane(!style_gallery_->visible(*custom) && document_->snapshot() == before_gallery,"Removing gallery membership edited the document");
            style_action(Action::gallery,"pane-fixture");
            require_pane(gallery_item("pane-fixture") == custom && style_gallery_->visible(*custom),"Restoring gallery membership recreated the tile");
            style_action(Action::next_use,"pane-fixture");
            require_pane(active_->selected_paragraph() == following && document_->snapshot() == before_gallery,"Style usage navigation failed or edited text");
            active_->editor().select({{{following,0}},{{following,find_paragraph(*document_->snapshot(),following).text.size()}}});
            CharacterFormatPatch effect; effect.shadow = true; active_->editor().format_characters(effect);
            style_action(Action::update,"pane-fixture");
            require_pane(find_named_style(*document_->snapshot(),fixture).character.shadow == true,"Update style did not capture current character formatting");
            // A style-specific Modify action must target that row, not the caret's
            // unrelated style; Cancel leaves the captured revision unchanged.
            struct PaneDialog { bool observed = false; } dialog_probe;
            auto cancel_style = [](void* p) {
                auto* modal = Fl::modal(); if (!modal) return;
                auto* name = dynamic_cast<Fl_Input*>(font_control(*modal,"Name"));
                auto* cancel = font_control(*modal,"Cancel");
                if (name && cancel) { static_cast<PaneDialog*>(p)->observed = std::string_view(name->value()) == "Pane fixture"; cancel->do_callback(); }
            };
            const auto before_dialog = document_->snapshot();
            Fl::add_timeout(.02,cancel_style,&dialog_probe); style_action(Action::modify,"pane-fixture"); Fl::remove_timeout(cancel_style,&dialog_probe);
            require_pane(dialog_probe.observed && document_->snapshot() == before_dialog,"Style-specific Modify selected the wrong draft or Cancel edited text");
            style_action(Action::remove,"pane-fixture");
            require_pane(!style_gallery_->visible(*custom),"Deleted style retained an actionable gallery tile");
            execute(undo);
            require_pane(find_named_style(*document_->snapshot(),fixture).key == "pane-fixture" && style_gallery_->visible(*custom),"Undo did not restore the style and its retained gallery tile");
            wait_layout();
            // Keep a floating native pane open when the synthetic owner closes;
            // Host must hide it so Fl::run cannot hang on an orphan window.
            dock_host_->float_panel(*style_dock_,140,180);
        }
#endif
        enter_stage("closing synthetic windows");
        Fl::add_timeout(0.2, [](void* p) { static_cast<Fl_Double_Window*>(p)->hide(); }, &window_);
    }
    return Fl::run();
    } catch (const std::exception& error) {
        if (smoke) {
#ifdef TYPELIOR_PAGED_PREVIEW
            const auto range=active_->editor().selection();
            std::cerr<<"Synthetic selection "<<range.first.position.paragraph<<':'<<range.first.position.byte_offset
                <<" -> "<<range.last.position.paragraph<<':'<<range.last.position.byte_offset
                <<", paragraph bytes="<<find_paragraph(*document_->snapshot(),range.last.position.paragraph).text.size()<<'\n';
#endif
            throw std::runtime_error(std::string("Smoke stage ")+stage+": "+error.what());
        }
        throw;
    }
}

// Test-only callers supply an isolated path. This exercises actual startup,
// automatic storage and restart without reading normal user recovery files.
int Application::recovery_test() {
    if (!recovery_) throw std::logic_error("Recovery test requires an explicit store");
    document_->edit("Application recovery test", [](Edit& edit) { edit.insert({1, 0}, "Persisted caf\xC3\xA9. ");
        const auto id = typelior::ensure_preset(edit, typelior::ParagraphPreset::normal); edit.apply_named_style(1, id);
        edit.format_characters(1, 0, 9, {{}, {}, true, {}}); });
    recovery_->flush();
    const auto loaded = typelior::read_recovery(recovery_path_);
    if (!loaded || typelior::encode_checkpoint(loaded->checkpoint) != typelior::encode_checkpoint(document_->checkpoint()))
        throw std::runtime_error("Application recovery did not publish the complete revision");
    return 0;
}

// Startup failures are reported before returning a nonzero status to CTest/shell.
int main(int argc, char** argv) {
    try {
#ifdef TYPELIOR_TEST_CAPTURE
#if defined(TYPELIOR_PAGED_PREVIEW) && defined(_WIN32)
        if (argc == 3 && std::string_view(argv[1]) == "--font-probe") return typelior::system_font_probe(utf8_path(argv[2]));
#endif
        if (argc == 3 && std::string_view(argv[1]) == "--recovery-smoke") {
#ifdef TYPELIOR_PAGED_PREVIEW
            typelior::use_system_fonts(false);
#endif
            Application application(true, utf8_path(argv[2]));
            return application.recovery_test();
        }
#endif
        int maximum_arguments = 2;
#ifdef TYPELIOR_TEST_CAPTURE
        maximum_arguments = 3;
#endif
        if (argc > maximum_arguments || (argc >= 2 && std::string_view(argv[1]) != "--smoke" && std::string_view(argv[1]) != "--system-font-smoke")) {
            std::cerr << "Usage: typelior [--smoke]\n";
            return 2;
        }
#ifdef TYPELIOR_PAGED_PREVIEW
        typelior::use_system_fonts(argc < 2 || (argc >= 2 && std::string_view(argv[1]) == "--system-font-smoke"));
#endif
        FLTK_Css::use_flat_scheme();
        Application application(argc >= 2);
        return application.run(argc >= 2, argc == 3 ? argv[2] : nullptr);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
