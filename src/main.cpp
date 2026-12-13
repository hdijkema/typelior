// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#include <fltk_writer/view.h>
#include "recovery.h"
#include "presentation.h"
#include "formatting.h"
#include "style_dialog.h"
#include "style_properties.h"
#include "style_pane.h"
#include <fltk_dock.h>
#include <fltk_utils/window_state.h>
#include <fltk_utils/optional_number.h>
#include <fltk_utils/size_grid.h>
#include <fltk_utils/modeless_popup.h>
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
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <sstream>

#if defined(TYPELIOR_TEST_CAPTURE) && defined(TYPELIOR_PAGED_PREVIEW) && defined(_WIN32)
namespace typelior { int system_font_probe(const std::filesystem::path& output); }
#endif

using namespace fltk_writer;

// FLTK environment values and argv are UTF-8; preserve them as Windows Unicode paths.
std::filesystem::path utf8_path(const char* value) {
    const std::string_view text(value);
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

#ifdef TYPELIOR_PAGED_PREVIEW
#endif

// Stop callbacks while their borrowed widgets/controllers still exist.
Application::~Application() {
#ifdef TYPELIOR_PAGED_PREVIEW
    table_toolbar_.reset();table_toolbar_source_.reset();
#endif
    Fl::remove_timeout(poll,this); Fl::remove_timeout(style_dispatch,this);
    if(style_dock_) style_dock_->resize_callback({});
    for(auto& [button,preview]:gallery_previews_) button->image(nullptr);
}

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
    menu->add("&File/&Open DOCX...", FL_CTRL + 'o', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->open_docx_dialog();
    }, this);
    menu->add("&File/&Save", FL_CTRL + 's', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->save_docx_file(false);
    }, this, FL_MENU_INACTIVE);
    menu->add("&File/Save &as DOCX...", FL_CTRL + FL_SHIFT + 's', [](Fl_Widget*, void* p) {
        static_cast<Application*>(p)->save_docx_file(true);
    }, this, FL_MENU_DIVIDER);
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
    menu->add("&Table/Delete &row", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(row_remove); }, this);
    menu->add("&Table/Delete &column", 0, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(column_remove); }, this);
#endif
    menu->add("&File/Keep latest recovery only", 0, [](Fl_Widget*, void* p) {
        auto& app = *static_cast<Application*>(p);
        if (app.recovery_) app.recovery_->retain(1);
    }, this);
    menu->add("&View/Language/English",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->language("en"); },this,FL_MENU_RADIO);
    menu->add("&View/Language/Nederlands",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->language("nl"); },this,FL_MENU_RADIO);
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
    auto& list_column=paragraph.add_column(34,2);
    auto* bullets=action_button("",list_bullets,typelior::icons::list_bullets,20);
    bullets->resize(0,0,32,28);bullets->type(FL_TOGGLE_BUTTON);bullets->tooltip("Bullets");list_column.add_control(*bullets);
    auto* numbered=action_button("",list_numbered,typelior::icons::list_numbered,20);
    numbered->resize(0,0,32,28);numbered->type(FL_TOGGLE_BUTTON);numbered->tooltip("Numbering");list_column.add_control(*numbered);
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
    auto* settings = action_button("", toggle_formatting_marks, typelior::icons::paragraph, 20);
    settings->resize(96, 0, 40, 28); settings->tooltip("Show/hide formatting marks (Ctrl+Shift+8)"); settings->type(FL_TOGGLE_BUTTON);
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
    menu->add("&Insert/&Hyperlink...",FL_CTRL|'k',[](Fl_Widget*,void* p) { static_cast<Application*>(p)->hyperlink_dialog(); },this);
    menu->add("&Insert/Remove hyperlink",0,[](Fl_Widget*,void* p) { static_cast<Application*>(p)->remove_hyperlink(); },this);
    menu->add("&Format/&Lists/&Bullets",FL_CTRL|FL_SHIFT|'l',[](Fl_Widget*,void* p) {static_cast<Application*>(p)->execute(list_bullets);},this);
    menu->add("&Format/&Lists/&Numbering",FL_CTRL|FL_SHIFT|'7',[](Fl_Widget*,void* p) {static_cast<Application*>(p)->execute(list_numbered);},this);
    menu->add("&Format/&Lists/Remove numbering",0,[](Fl_Widget*,void* p) {static_cast<Application*>(p)->execute(list_none);},this);
    menu->add("&Format/&Lists/Restart at 1",0,[](Fl_Widget*,void* p) {static_cast<Application*>(p)->execute(list_restart);},this);
    menu->add("&Format/&Lists/Continue previous list",0,[](Fl_Widget*,void* p) {static_cast<Application*>(p)->execute(list_continue);},this);
    menu->add("&View/Formatting &marks",FL_CTRL|FL_SHIFT|'8',[](Fl_Widget*,void* p) {
        static_cast<Application*>(p)->execute(toggle_formatting_marks);
    },this,FL_MENU_TOGGLE);
    auto& insert_page = ribbon_->add_page("&Insert");
    auto& tables = insert_page.add_group("Tables", 156);
    auto* table_action=action_button("Table",table_picker,typelior::icons::table,28,true);
    create_table_picker(*table_action,tables);
    auto& view_page = ribbon_->add_page("&View");
    auto& zoom = view_page.add_group("Zoom", 216);
    button(zoom, "Zoom in", zoom_in, 0, 0, 96, 28);
    button(zoom, "Zoom out", zoom_out, 102, 0, 96, 28);
    button(zoom, "Fit width", fit_width, 0, 33, 198, 28);
    auto& workspace = view_page.add_group("Workspace", 228);
    button(workspace, "New window", new_shared_window, 0, 0, 210, 28);
    button(workspace, "Dark workspace", toggle_dark, 0, 33, 210, 28)->type(FL_TOGGLE_BUTTON);
    table_page_ = &ribbon_->add_page("Table &layout");
    // Match the reference hierarchy with small table actions, a deletion menu,
    // one prominent insertion action and three stacked merge/split rows.
    auto table_button=[&](const char* label,Command command,const char* svg,int size=16,bool large=false) {
        auto* widget=action_button(label,command,svg,size,large);
        if(!large) { widget->align(FL_ALIGN_INSIDE|FL_ALIGN_LEFT|FL_ALIGN_IMAGE_NEXT_TO_TEXT); widget->label_image_spacing(4); }
        return widget;
    };
    auto& table_actions=table_page_->add_group("Table");
    table_actions.collapse_priority(0);
    auto& table_column=table_actions.add_column(150);
    auto* select_strip=new Fl_Group(0,0,150,20);
    auto* select_split=new fltk_ribbon::SplitButton(*table_button("Select",table_select_menu,typelior::icons::layout_select),*ribbon_menu(),false);
    select_split->resize(0,0,116,20);
    table_select_menu_=&select_split->menu();
    select_split->action().tooltip("Select a cell, row, column or table");
    table_select_menu_->tooltip("Table selection options");
    for(const char* label:{"Cell","Row","Column","Whole table"})
        table_select_menu_->add(label,0,[](Fl_Widget* widget,void* context) {
            auto& menu=*static_cast<Fl_Menu_Button*>(widget);
            const Command commands[]{select_cell,select_row,select_column,select_table_all};
            if(menu.value()>=0 && menu.value()<4) static_cast<Application*>(context)->execute(commands[menu.value()]);
        },this);
    select_strip->resizable(nullptr); select_strip->end(); table_column.add_control(*select_strip);
    table_column.add_control(*table_button("Properties",table_properties,typelior::icons::layout_properties));
    auto& insertion=table_page_->add_group("Rows and columns");
    insertion.collapse_priority(10);
    auto* delete_split=new fltk_ribbon::SplitButton(*table_button("Delete",table_delete_menu,typelior::icons::layout_delete,28,true),*ribbon_menu());
    table_delete_menu_=&delete_split->menu();
    delete_split->action().tooltip("Choose what to delete"); table_delete_menu_->tooltip("Table deletion options");
    for(const char* label:{"Delete row","Delete column","Delete table"})
        table_delete_menu_->add(label,0,[](Fl_Widget* widget,void* context) {
            auto& menu=*static_cast<Fl_Menu_Button*>(widget);
            const Command commands[]{row_remove,column_remove,table_remove};
            if(menu.value()>=0 && menu.value()<3) static_cast<Application*>(context)->execute(commands[menu.value()]);
        },this);
    insertion.add_column(72).add_control(*delete_split,3);
    insertion.add_column(86).add_control(*table_button("Insert row\nabove",row_above,typelior::icons::layout_insert_above,28,true),3);
    auto& insert_buttons=insertion.add_column(154);
    insert_buttons.add_control(*table_button("Row below",row_below,typelior::icons::layout_insert_below));
    insert_buttons.add_control(*table_button("Column left",column_left,typelior::icons::layout_insert_left));
    insert_buttons.add_control(*table_button("Column right",column_right,typelior::icons::layout_insert_right));
    auto& merging=table_page_->add_group("Merge");
    merging.collapse_priority(20);
    auto& merge_buttons=merging.add_column(186);
    merge_buttons.add_control(*table_button("Merge cells",cells_merge,typelior::icons::layout_merge));
    merge_buttons.add_control(*table_button("Split cells",cells_split,typelior::icons::layout_split_cells));
    auto* split_table_button=new fltk_ribbon::SplitButton(*table_button("Split table",table_split,typelior::icons::layout_split_table),*ribbon_menu(),false);
    table_join_menu_=&split_table_button->menu(); table_join_menu_->tooltip("Table split and join options");
    table_join_menu_->add("Join next table",0,[](Fl_Widget*,void* context) { static_cast<Application*>(context)->execute(tables_join); },this);
    merge_buttons.add_control(*split_table_button);
    auto& sizing=table_page_->add_group("Cell size");
    sizing.collapse_priority(30);
    auto& size_buttons=sizing.add_column(184);
    auto* fit_menu=new fltk_ribbon::SplitButton(*table_button("Automatic widths",automatic_columns,typelior::icons::layout_automatic_width),*ribbon_menu(),false);
    // Native menu callbacks borrow this Application for their widget lifetime.
    auto& fit_choices=fit_menu->menu(); fit_choices.clear();
    fit_choices.add("Fit contents",0,[](Fl_Widget*,void* context) { static_cast<Application*>(context)->execute(fit_contents); },this);
    fit_choices.add("Fit window",0,[](Fl_Widget*,void* context) { static_cast<Application*>(context)->execute(fit_window); },this);
    fit_choices.add("Fixed columns",0,[](Fl_Widget*,void* context) { static_cast<Application*>(context)->execute(fixed_columns); },this);
    size_buttons.add_control(*fit_menu);
    size_buttons.add_control(*table_button("Equal columns",distribute_columns,typelior::icons::layout_distribute_columns));
    size_buttons.add_control(*table_button("Row height...",row_height_settings,typelior::icons::row_height));
    auto& sizing_more=sizing.add_column(150);
    sizing_more.add_control(*table_button("Equal rows",distribute_rows,typelior::icons::layout_distribute_rows));
    sizing_more.add_control(*table_button("Fit contents",fit_contents,typelior::icons::layout_automatic_width));
    sizing_more.add_control(*table_button("Cell properties...",cell_properties,typelior::icons::layout_properties));
    table_design_page_=&ribbon_->add_page("Table &design");
    auto& design=table_design_page_->add_group("Borders"); design.collapse_priority(30);
    auto& border_parameters=design.add_column(136);
    table_border_line_=new Fl_Css_Widget<Fl_Choice>(presentation_.stylesheet(),0,0,136,20);
    table_border_line_->tooltip("Border line style");
    for(auto label:{"Solid","Dotted","Dashed","Double"}) table_border_line_->add(label);table_border_line_->value(0);
    command_buttons_.push_back({table_border_line_,table_appearance});border_parameters.add_control(*table_border_line_);
    table_border_weight_=new Fl_Css_Widget<Fl_Choice>(presentation_.stylesheet(),0,0,136,20);
    table_border_weight_->tooltip("Border width");
    for(auto label:{"0.25 pt","0.5 pt","0.75 pt","1 pt","1.5 pt","2.25 pt","3 pt","4.5 pt","6 pt"}) table_border_weight_->add(label);table_border_weight_->value(1);
    command_buttons_.push_back({table_border_weight_,table_appearance});border_parameters.add_control(*table_border_weight_);
    auto* pen=new Fl_Css_Widget<fltk_colorchooser::Button>(presentation_.stylesheet(),0,0,136,20,"Pen color");
    pen->css_type("button");pen->css_classes({"ribbon"});pen->tooltip("Border color");pen->selected_color(0);
    pen->translator([this](std::string_view key) {return presentation_.tr(key);});table_border_color_=pen;
    command_buttons_.push_back({pen,table_appearance});border_parameters.add_control(*pen);
    auto* borders_split=new fltk_ribbon::SplitButton(*table_button("Borders",table_border_apply,typelior::icons::table_borders,28,true),*ribbon_menu());
    table_borders_menu_=&borders_split->menu();table_borders_menu_->tooltip("Table border options");
    for(auto label:{"No borders","All borders","Outside borders","Inside borders","Top border","Right border","Bottom border","Left border","Inside horizontal","Inside vertical","Borders and shading..."})
        table_borders_menu_->add(label,0,[](Fl_Widget* widget,void* context) {
            auto& app=*static_cast<Application*>(context);const int index=static_cast<Fl_Menu_Button*>(widget)->value();
            if(index==10) {app.execute(table_appearance);return;}
            if(index<0 || index>9) return;
            app.table_border_clear_=index==0;app.table_border_scope_=index==0 ? 0 : index-1;app.execute(table_border_apply);
        },this);
    design.add_column(78).add_control(*borders_split,3);
    auto* border_dialog=new Fl_Css_Widget<fltk_ribbon::DialogLauncher>(presentation_.stylesheet(),0,0,16,16);
    border_dialog->css_classes({"ribbon"});border_dialog->tooltip("Borders and shading...");
    border_dialog->callback([](Fl_Widget*,void* context) {static_cast<Application*>(context)->execute(table_appearance);},this);
    command_buttons_.push_back({border_dialog,table_appearance});design.launcher(*border_dialog);
    auto& shading=table_design_page_->add_group("Shading");shading.collapse_priority(20);
    auto* fill=new Fl_Css_Widget<fltk_colorchooser::Button>(presentation_.stylesheet(),0,0,1,1);
    fill->css_type("button");fill->css_classes({"ribbon"});fill->tooltip("Cell fill");fill->selected_color(0xffff00);
    fill->translator([this](std::string_view key) {return presentation_.tr(key);});table_fill_color_=fill;
    fill->callback([](Fl_Widget*,void* context) {static_cast<Application*>(context)->execute(table_fill_set);},this);
    auto* shade_split=new fltk_ribbon::SplitButton(*table_button("Shading",table_fill_set,typelior::icons::table_shading,28,true),*fill);
    shading.add_column(86).add_control(*shade_split,3);
    auto& table_styles=table_design_page_->add_group("Table style");
    auto& style_controls=table_styles.add_column(160);
    table_style_choice_=new Fl_Css_Widget<Fl_Choice>(presentation_.stylesheet(),0,0,160,20);
    table_style_choice_->tooltip("Table style");
    for(const auto* name:{"Grid","Plain","Blue","Gray","Green"}) table_style_choice_->add(name);
    table_style_choice_->callback([](Fl_Widget*,void* p) { static_cast<Application*>(p)->execute(table_style_set); },this);
    command_buttons_.push_back({table_style_choice_,table_style_set}); style_controls.add_control(*table_style_choice_);
    style_controls.add_control(*table_button("Header rows...",header_rows_settings,typelior::icons::repeat_header));
    auto& flags=table_design_page_->add_group("Table style options");
    fltk_ribbon::Column* flag_column=nullptr; int flag_index=0;
    for(auto [caption,command]:{std::pair{"Header row",table_style_header},{"Total row",table_style_total},{"Banded rows",table_style_rows},{"First column",table_style_first},{"Last column",table_style_last},{"Banded columns",table_style_columns}}) {
        if(flag_index++%3==0) flag_column=&flags.add_column(160);
        auto* field=new Fl_Css_Widget<Fl_Check_Button>(presentation_.stylesheet(),0,0,160,20); field->css_classes({"ribbon"}); field->copy_label(caption);
        field->callback([](Fl_Widget* widget,void* context) { auto& app=*static_cast<Application*>(context); for(auto [control,action]:app.command_buttons_) if(control==widget) { app.execute(action); return; } },this);
        command_buttons_.push_back({field,command}); flag_column->add_control(*field);
    }
    auto& cell_alignment=table_page_->add_group("Alignment");
    cell_alignment.collapse_priority(25);
    auto& cell_align_buttons=cell_alignment.add_column(104);
    cell_align_buttons.add_control(*table_button("Top",cell_top,typelior::icons::cell_align_top));
    cell_align_buttons.add_control(*table_button("Middle",cell_middle,typelior::icons::cell_align_middle));
    cell_align_buttons.add_control(*table_button("Bottom",cell_bottom,typelior::icons::cell_align_bottom));
    for(auto& [widget,command]:command_buttons_)
        if(command==cell_top || command==cell_middle || command==cell_bottom) static_cast<Fl_Button*>(widget)->type(FL_TOGGLE_BUTTON);
    for(const auto& [widget,command]:command_buttons_) {
        const char* tip=nullptr;
        switch(command) {
        case row_above: tip="Insert row above selection"; break;
        case row_below: tip="Insert row below selection"; break;
        case column_left: tip="Insert column left of selection"; break;
        case column_right: tip="Insert column right of selection"; break;
        case row_remove: tip="Delete selected rows and their contents"; break;
        case column_remove: tip="Delete selected columns and their contents"; break;
        case table_remove: tip="Delete this table and its contents"; break;
        case cells_merge: tip="Merge selected cells, retaining their contents"; break;
        case cells_split: tip="Split the selected cell into rows and columns"; break;
        case table_split: tip="Split table before the selected row"; break;
        case tables_join: tip="Join the compatible table following this table"; break;
        case distribute_columns: tip="Distribute selected columns evenly"; break;
        case automatic_columns: tip="Restore automatic column widths"; break;
        case table_properties: tip="Table properties"; break;
        case row_height_settings: tip="Set automatic, minimum or exact row height"; break;
        case header_rows_settings: tip="Repeat leading table rows on continuation pages"; break;
        case distribute_rows: tip="Make selected rows as tall as the tallest row"; break;
        case fit_contents: tip="Fit columns to their text and nested contents"; break;
        case cell_properties: tip="Set cell margins, alignment and text direction"; break;
        case cell_top: tip="Align cell contents at the top"; break;
        case cell_middle: tip="Align cell contents in the middle"; break;
        case cell_bottom: tip="Align cell contents at the bottom"; break;
        default: break;
        }
        if(tip) {
            widget->tooltip(tip);
            if(widget->h()<=32) widget->label_image_spacing(4);
        }
    }
    ribbon_->available(*table_page_, false); ribbon_->available(*table_design_page_,false);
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
    configure_table_context(*left_);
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
        char tag[8]{}; preferences_->get("language",tag,"nl",sizeof(tag));
        presentation_.language(std::string_view(tag)=="en" ? "en" : "nl");
        char directory[1024]{}; preferences_->get("docxDirectory",directory,"",sizeof(directory));
        docx_directory_=directory;
#ifdef TYPELIOR_PAGED_PREVIEW
        int marks=0; preferences_->get("formattingMarks",marks,0); formatting_marks_=marks!=0;
        left_->formatting_marks(formatting_marks_);
#endif
    }
    selection();
    connection_ = document_->observe(changed, this);
    save_item_ = const_cast<Fl_Menu_Item*>(menu_->find_item("&File/&Save"));
    for (int i = 0; i < menu_->size(); ++i)
        if (menu_->text(i)) menu_ids_.push_back({i, menu_->text(i)});
    auto labels = [&](auto& self, Fl_Group& group) -> void {
        for (int i = 0; i < group.children(); ++i) {
            auto* child = group.child(i);
            if (style_pane_ && child == &style_pane_->widget()) continue;
            if (child != status_ && child->label() && *child->label()) label_ids_.push_back({child, child->label()});
            if (child != bold_button_ && child != italic_button_ && child->tooltip()) tooltip_ids_.push_back({child, child->tooltip()});
            if(auto* control=dynamic_cast<Fl_Menu_*>(child); control && control!=menu_)
                for(int index=0;index<control->size();++index)
                    if(control->text(index)) control_menu_ids_.push_back({control,index,control->text(index)});
            if (auto* nested = dynamic_cast<Fl_Group*>(child); nested && child != left_) self(self, *nested);
        }
    };
    labels(labels, window_);
    retranslate(); theme(false);
    layout_chrome();
    status();
    if (!smoke || !recovery_override.empty()) {
        recovery_ = std::make_unique<typelior::RecoveryStore>(recovery_path, document_, recovery_sequence);
        Fl::add_timeout(.25, poll, this);
    }
}

// Ribbon and dock use the same canonical renderer. Cache by resolved style,
// caption, physical density and tile size; ordinary typing keeps the images.
void Application::refresh_style_previews() {
    const auto state = document_->snapshot();
    const float density=Fl::screen_scale(window_.screen_num());
    const bool same_size=std::all_of(gallery_previews_.begin(),gallery_previews_.end(),[](const auto& entry) {
        return entry.second.width==std::max(1,entry.first->w()-8) && entry.second.height==std::max(1,entry.first->h()-4);
    });
    if(gallery_initialized_ && gallery_definitions_==state->styles && gallery_density_==density && same_size) return;
    gallery_definitions_=state->styles; gallery_initialized_=true; gallery_density_=density;
    auto sample=[&](fltk_ribbon::GalleryItem& button,const ParagraphStyle& style,const std::string& key) {
        const auto caption=presentation_.style_caption(key,style.name);
        button.copy_label(caption.c_str()); button.list_row(true);
        const int width=std::max(1,button.w()-8),height=std::max(1,button.h()-4);
        auto& cached=gallery_previews_[&button];
        if(cached.rendering && cached.style==style && cached.caption==caption && cached.width==width && cached.height==height && cached.density==density) return;
        button.image(nullptr);
        cached.style=style; cached.caption=caption; cached.width=width; cached.height=height; cached.density=density;
        cached.rendering=std::make_unique<typelior::StylePreview>(false);
        try {
            cached.rendering->update(style,width,height,density,caption,true);
            button.image(cached.rendering->image());
        } catch(...) { cached.rendering.reset(); } // Caption remains usable if a preview font cannot load.
        button.redraw();
    };
    for(const auto& [button,preset]:style_buttons_) {
        auto style=typelior::preset_style(preset);
        const auto key=typelior::preset_definition(preset).key;
        for(const auto& entry:state->styles) if(entry.key==key) { style=resolve_named_style(*state,entry.id); break; }
        sample(*button,style,key);
    }
    for(auto& binding:extra_styles_) {
        const auto found=std::find_if(state->styles.begin(),state->styles.end(),[&](const auto& style) { return style.key==binding->key; });
        style_gallery_->visible(*binding->button,binding->wanted && found!=state->styles.end());
        if(found==state->styles.end()) { binding->button->image(nullptr); gallery_previews_.erase(binding->button); continue; }
        sample(*binding->button,resolve_named_style(*state,found->id),found->key);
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
    update_title();
    for (const auto& [widget, id] : label_ids_) widget->copy_label(presentation_.tr(id).c_str());
    for (const auto& [widget, id] : tooltip_ids_) widget->copy_tooltip(presentation_.tr(id).c_str());
    for (const auto& [index, id] : menu_ids_) menu_->replace(index, presentation_.tr(id).c_str());
    for (const auto& entry : control_menu_ids_) entry.menu->replace(entry.index,presentation_.tr(entry.id).c_str());
    for (const auto& [index,id] : menu_ids_)
        if(id=="English" || id=="Nederlands") menu_->mode(index,FL_MENU_RADIO|((id=="Nederlands")== (presentation_.language()=="nl") ? FL_MENU_VALUE : 0));
    if (paste_menu_) paste_menu_->replace(0, presentation_.tr("Paste plain text").c_str());
#ifdef TYPELIOR_PAGED_PREVIEW
    left_->pending_label(presentation_.tr("Laying out document..."));
    if(table_size_menu_) table_size_menu_->more_caption(presentation_.tr("Insert table..."));
    for (auto& extra : extra_windows_) extra.view->pending_label(presentation_.tr("Laying out document..."));
#endif
    if (style_pane_) style_pane_->retranslate();
    gallery_initialized_=false; refresh_style_previews();
    font_choice_->captions(presentation_.tr("Recent fonts"),presentation_.tr("All fonts"),presentation_.tr("No matching fonts"));
    ribbon_->layout();
    window_.redraw();
}

// Language changes only chrome. Tests have no preferences owner, and authored
// text/style names, the current selection and document history remain untouched.
void Application::language(std::string_view tag) {
    presentation_.language(tag);
    if(preferences_) { preferences_->set("language",std::string(tag).c_str()); preferences_->flush(); }
    retranslate(); status();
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

// Grid selection supplies canonical paragraph IDs; ordinary ranges keep the
// established half-open paragraph formatting policy.
std::vector<ParagraphId> Application::format_targets() const {
#ifdef TYPELIOR_PAGED_PREVIEW
    if(active_->editor().block_selection() || active_->table_selection()) return active_->editor().selected_paragraphs();
#endif
    return typelior::paragraph_targets(document_->snapshot(),format_range());
}

// Character state follows exact selection/typing attributes; paragraph properties
// retain touched-paragraph scope. There is still only one canonical text model.
typelior::ParagraphFormat Application::format_values() const {
    auto values = typelior::paragraph_format_for(document_->snapshot(), format_targets());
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
    values.ligatures = characters.ligatures;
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
        const bool character = patch.family || patch.size || patch.bold || patch.italic || patch.underline || patch.strike || patch.color || patch.highlight || patch.script || patch.underline_color || patch.shadow || patch.outline || patch.emboss || patch.engrave || patch.small_caps || patch.all_caps || patch.hidden || patch.scale_percent || patch.tracking || patch.baseline_raise || patch.kerning || patch.kerning_minimum || patch.ligatures;
        const bool paragraph = patch.alignment || patch.before || patch.after || patch.left || patch.right || patch.first || patch.page_break_before || patch.tabs || patch.line_spacing || patch.keep_with_next || patch.keep_lines || patch.widow_control || patch.contextual_spacing;
        if (character && paragraph) throw std::logic_error("Character and paragraph controls require separate commands");
        if (character) {
            // Validate exact resources on a private candidate before changing authored state.
            auto validation = std::make_shared<Document>(document_->checkpoint());
            TextEditor editor(validation); editor.select(active_->editor().selection());
            if(const auto grid=active_->table_selection()) {
                const auto& table=find_table(*validation->snapshot(),grid->table);
                editor.select_cells(table.id,table_cell_at(table,grid->row,grid->column),table_cell_at(table,grid->row+grid->rows-1,grid->column+grid->columns-1));
            }
            const auto insertion = active_->editor().insertion_style();
            if (!editor.table_selection() && editor.selection().first.position.paragraph == editor.selection().last.position.paragraph && editor.selection().first.position.byte_offset == editor.selection().last.position.byte_offset)
                editor.format_characters(character_patch(insertion));
            editor.format_characters({patch.family, patch.size, patch.bold, patch.italic,patch.underline,patch.strike,patch.color,patch.highlight,patch.script,patch.underline_color,patch.shadow,patch.outline,patch.emboss,patch.engrave,patch.small_caps,patch.all_caps,patch.hidden,patch.scale_percent,patch.tracking,patch.baseline_raise,patch.kerning,patch.kerning_minimum,patch.ligatures});
            typelior::font_catalog().ensure(editor.insertion_style());
            typelior::font_catalog().ensure_document(validation->snapshot());
            sync_font_resources();
            active_->editor().format_characters({patch.family, patch.size, patch.bold, patch.italic,patch.underline,patch.strike,patch.color,patch.highlight,patch.script,patch.underline_color,patch.shadow,patch.outline,patch.emboss,patch.engrave,patch.small_caps,patch.all_caps,patch.hidden,patch.scale_percent,patch.tracking,patch.baseline_raise,patch.kerning,patch.kerning_minimum,patch.ligatures});
        }
        else typelior::apply_format_to(*document_, format_targets(), patch);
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
            values.underline_color,values.shadow,values.outline,values.emboss,values.engrave,values.small_caps,values.all_caps,values.hidden,values.scale_percent,values.tracking,values.baseline_raise,values.kerning,values.kerning_minimum,values.ligatures};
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
        patch.ligatures = c.ligatures;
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
        typelior::apply_preset_to(validation, format_targets(), preset);
        typelior::font_catalog().ensure_document(validation.snapshot()); sync_font_resources();
#endif
        typelior::apply_preset_to(*document_, format_targets(), preset);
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
    const auto values = typelior::paragraph_format_for(state,format_targets());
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
            definition.layout.contextual_spacing=layout.contextual_spacing; definition.layout.line_spacing=layout.line_spacing; definition.layout.keep_with_next=layout.keep_with_next;
            definition.layout.keep_lines=layout.keep_lines; definition.layout.widow_control=layout.widow_control;
        }
        const auto targets = command == Action::apply ? format_targets() : std::vector<ParagraphId>{};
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
        const auto values = typelior::paragraph_format_for(state, format_targets());
        if (auto change = typelior::edit_styles(state, values.style_id.value_or(0), presentation_, dark_,key,create)) {
            const auto targets = change->action == typelior::StyleAction::apply ? format_targets() : std::vector<ParagraphId>{};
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
        const auto values=typelior::paragraph_format_for(document_->snapshot(),format_targets());
        NamedStyle draft; draft.name="Selected paragraphs"; draft.based_on=values.style_id.value_or(0);
#ifdef TYPELIOR_PAGED_PREVIEW
        draft.character=character_patch(active_->editor().insertion_style());
#endif
        draft.layout.alignment=values.alignment; draft.layout.space_before=values.before; draft.layout.space_after=values.after;
        draft.layout.left_indent=values.left; draft.layout.right_indent=values.right; draft.layout.first_line_indent=values.first;
        draft.layout.page_break_before=values.page_break_before; draft.layout.tabs=values.tabs; draft.layout.line_spacing=values.line_spacing;
        draft.layout.contextual_spacing=values.contextual_spacing; draft.layout.keep_with_next=values.keep_with_next; draft.layout.keep_lines=values.keep_lines; draft.layout.widow_control=values.widow_control;
        if(typelior::edit_style_properties(typelior::StylePropertyPage::paragraph,draft,document_->snapshot(),presentation_,dark_,true)) {
            const auto& layout=draft.layout; typelior::ParagraphFormatPatch patch;
            patch.alignment=layout.alignment; patch.before=layout.space_before; patch.after=layout.space_after;
            patch.left=layout.left_indent; patch.right=layout.right_indent; patch.first=layout.first_line_indent;
            patch.page_break_before=layout.page_break_before; patch.tabs=layout.tabs; patch.line_spacing=layout.line_spacing;
            patch.contextual_spacing=layout.contextual_spacing; patch.keep_with_next=layout.keep_with_next; patch.keep_lines=layout.keep_lines; patch.widow_control=layout.widow_control;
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
    if(!active_->editable()) throw std::logic_error("View is read-only");
    if(active_->table_selection()) throw std::invalid_argument("Place the cursor in a cell or paragraph before inserting a table");
    auto candidate=std::make_shared<Document>(document_->checkpoint()); TextEditor preview(candidate);
    preview.select(active_->selection()); preview.insert_table(rows,columns);
    (void)session_->preview(candidate->snapshot());
    active_->insert_table(rows, columns); active_->focus_editor();
}

// A secondary window shares document/layout/history and owns only its own widgets.
void Application::new_window() {
    auto window = std::make_unique<Fl_Double_Window>(800, 750, "Typelior | Shared document");
    auto* view = new Fl_Paged_Writer_View(0, 0, 800, 750, session_);
    configure_table_context(*view);
    view->formatting_marks(formatting_marks_);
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
        const auto& paragraph=find_paragraph(*document_->snapshot(),id);
        range_=document_->track({{{id,0}},{{id,paragraph.text.size()}}});
#ifdef TYPELIOR_PAGED_PREVIEW
        const bool inline_change=std::exchange(inline_status_pending_,false);
        if(inline_change && status_collapsed_ && status_view_==active_ && status_paragraph_==id &&
           status_undo_==document_->can_undo() && status_redo_==document_->can_redo()) {
            const auto selected=active_->editor().selection();
            const bool collapsed=selected.first.position.paragraph==selected.last.position.paragraph && selected.first.position.byte_offset==selected.last.position.byte_offset;
            if(collapsed && !active_->table_selection() && !active_->editor().block_selection() && status_character_==active_->editor().insertion_style()) return;
        }
#endif
        status();
    } catch (const std::exception& error) { report_error(error); }
}

// Surface authored formatting and tracked selection metadata. The status text
// never substitutes for canonical page geometry in either view mode.
void Application::status() {
#ifdef TYPELIOR_PAGED_PREVIEW
    inline_status_pending_=false;
#endif
    refresh_style_previews();
    refresh_style_pane();
    const auto state = document_->snapshot();
    std::string message = presentation_.tr("Revision") + " " + std::to_string(state->revision) +
        " | " + presentation_.tr("Paragraphs") + " " + std::to_string(state->paragraphs.size());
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
        const auto caption = presentation_.style_caption(key,name);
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
    if (values.count > 1) message += " | " + presentation_.tr("Selected paragraphs") + ": " + std::to_string(values.count);
    if (!values.family || !values.size || !values.bold || !values.italic || !values.alignment || !values.style) message += " | " + presentation_.tr("Mixed formatting");
#ifdef TYPELIOR_PAGED_PREVIEW
    message += " | Zoom " + std::to_string(static_cast<int>(active_->zoom() * 100)) + "%";
#endif
    bool in_table = false,can_split_table=false,can_join_tables=false; std::size_t selected_cells=1;
#ifdef TYPELIOR_PAGED_PREVIEW
    in_table = !active_->editor().block_selection() && find_story(*state, paragraph_story(*state, selected)).kind == StoryKind::table_cell;
    if (table_page_) ribbon_->available(*table_page_, in_table);
    if(table_design_page_) ribbon_->available(*table_design_page_,in_table);
    if(in_table) {
        const auto& owner=find_story(*state,paragraph_story(*state,selected));
        const auto& table=find_table(*state,owner.owner); const auto range=active_->table_selection();
        const auto row=range ? range->row : table_cell_address(table,owner.id)->row;
        can_split_table=table_split_allowed(table,row) && active_->editable();
        can_join_tables=table_join_candidate(*state,table.id).has_value() && active_->editable();
    }
    if(const auto grid=active_->table_selection()) {
        selected_cells=0; const auto spans=table_cell_extents(find_table(*state,grid->table));
        for(const auto& a:spans) if(a.row>=grid->row && a.row<grid->row+grid->rows && a.column>=grid->column && a.column<grid->column+grid->columns) ++selected_cells;
    }
    // These indices are captured only after the complete menubar is built.
    // Preserve native submenu/divider flags while updating scope and availability.
    const auto selected_grid=active_->table_selection();
    for(const auto& [index,id]:menu_ids_) {
        bool controlled=false,enabled=in_table && active_->editable();
        if(id=="Formatting &marks") menu_->mode(index,FL_MENU_TOGGLE|(formatting_marks_ ? FL_MENU_VALUE : 0));
        if(id=="Delete &row") { menu_->replace(index,(presentation_.tr("Delete selected &rows")+" ("+std::to_string(selected_grid ? selected_grid->rows : 1)+")").c_str()); controlled=true; }
        if(id=="Delete &column") { menu_->replace(index,(presentation_.tr("Delete selected &columns")+" ("+std::to_string(selected_grid ? selected_grid->columns : 1)+")").c_str()); controlled=true; }
        if(id=="&Delete table") { menu_->replace(index,presentation_.tr("&Delete table and contents").c_str()); controlled=true; }
        if(id=="Insert row &above" || id=="Insert row &below" || id=="Insert column &left" || id=="Insert column &right") controlled=true;
        if(id=="&Table...") { const auto range=active_->selection(); controlled=true; enabled=active_->editable() && !selected_grid && range.first.position.paragraph==range.last.position.paragraph && range.first.position.byte_offset==range.last.position.byte_offset; }
        if(controlled) menu_->mode(index,(menu_->menu()[index].flags&~FL_MENU_INACTIVE)|(enabled ? 0 : FL_MENU_INACTIVE));
    }
#endif
    for (const auto& [widget, command] : command_buttons_) {
        bool enabled = true;
        if (command == undo) enabled = document_->can_undo();
        if(command==list_bullets || command==list_numbered) {
            const auto targets=format_targets();const auto kind=command==list_bullets ? ListKind::bullet : ListKind::decimal;
            const bool checked=!targets.empty() && std::all_of(targets.begin(),targets.end(),[&](auto id) {const auto list=find_paragraph(*state,id).list;return list && find_list(*state,list).kind==kind;});
            static_cast<Fl_Button*>(widget)->value(checked);
#ifdef TYPELIOR_PAGED_PREVIEW
            enabled=active_->editable();
#else
            enabled=false;
#endif
        }
        if (command == redo) enabled = document_->can_redo();
        if (command == table_remove || command == row_above || command == row_below || command == column_left || command == column_right || command == row_remove || command == column_remove || command == automatic_columns || command == select_cell || command == select_row || command == select_column || command == select_table_all || command == table_properties || command == distribute_columns || command == cells_merge || command == cells_split) enabled = in_table;
        if(command==cells_merge) enabled=in_table && selected_cells>1;
        if(command==cells_split) enabled=in_table && selected_cells==1;
        if(command==table_split) enabled=can_split_table;
        if(command==tables_join) enabled=can_join_tables;
#ifdef TYPELIOR_PAGED_PREVIEW
        if(command>=table_style_set && command<=table_style_columns) {
            enabled=in_table && active_->editable();
            if(in_table) {
                const auto& owner=find_story(*state,paragraph_story(*state,selected)); const auto& props=find_table(*state,owner.owner).properties;
                if(command==table_style_set) table_style_choice_->value(static_cast<int>(props.style));
                else {
                    const bool value=command==table_style_header ? props.header_row : command==table_style_total ? props.total_row : command==table_style_first ? props.first_column : command==table_style_last ? props.last_column : command==table_style_rows ? props.banded_rows : props.banded_columns;
                    static_cast<Fl_Button*>(widget)->value(value);
                }
            }
        }
        if(command==cell_top || command==cell_middle || command==cell_bottom) {
            enabled=in_table && active_->editable();
            const auto value=active_->editor().cell_vertical_alignment();
            const auto wanted=command==cell_top ? CellVerticalAlignment::top : command==cell_middle ? CellVerticalAlignment::center : CellVerticalAlignment::bottom;
            static_cast<Fl_Button*>(widget)->value(in_table && value==wanted);
        }
        if(command==automatic_columns || command==distribute_columns || command==table_properties || command==row_height_settings || command==header_rows_settings || command==cell_properties || command==table_appearance || command==table_border_apply || command==table_fill_set || command==fit_contents || command==fit_window || command==fixed_columns || command==distribute_rows) enabled=in_table && active_->editable();
        if(command==table_remove || command==row_remove || command==column_remove || command==row_above || command==row_below || command==column_left || command==column_right || command==cells_merge || command==cells_split) enabled=enabled && active_->editable();
#endif
        if(command==automatic_columns) if(auto* split=dynamic_cast<fltk_ribbon::SplitButton*>(widget->parent())) {
            if(enabled) split->menu().activate(); else split->menu().deactivate();
        }
        if(command==table_border_apply || command==table_fill_set) if(auto* split=dynamic_cast<fltk_ribbon::SplitButton*>(widget->parent())) {
            if(enabled) split->menu().activate(); else split->menu().deactivate();
        }
        if(command==table_select_menu) enabled=in_table;
        if(command==table_delete_menu) {
            enabled=in_table;
#ifdef TYPELIOR_PAGED_PREVIEW
            enabled=enabled && active_->editable();
#endif
        }
        if (command == table_insert || command == table_picker) {
#ifdef TYPELIOR_PAGED_PREVIEW
            const auto range = active_->selection();
            enabled = active_->editable() && !active_->table_selection() && range.first.position.paragraph == range.last.position.paragraph && range.first.position.byte_offset == range.last.position.byte_offset;
#endif
        }
        if (command == toggle_dark) static_cast<Fl_Button*>(widget)->value(dark_);
        if (command == toggle_formatting_marks) {
            static_cast<Fl_Button*>(widget)->value(formatting_marks_);
#ifndef TYPELIOR_PAGED_PREVIEW
            enabled=false;
#endif
        }
        if (enabled != bool(widget->active())) { if (enabled) widget->activate(); else widget->deactivate(); }
    }
#ifdef TYPELIOR_PAGED_PREVIEW
    // Arrow controls are independent of their primary action: joining may be
    // available on row one even though splitting at that row is invalid.
    if(table_delete_menu_) {
        const auto scope=active_->table_selection();
        table_delete_menu_->replace(0,(presentation_.tr("Delete selected rows")+" ("+std::to_string(scope ? scope->rows : 1)+")").c_str());
        table_delete_menu_->replace(1,(presentation_.tr("Delete selected columns")+" ("+std::to_string(scope ? scope->columns : 1)+")").c_str());
        table_delete_menu_->replace(2,presentation_.tr("Delete table and contents").c_str());
        if(in_table && active_->editable()) table_delete_menu_->activate(); else table_delete_menu_->deactivate();
    }
    if(table_join_menu_) {
        table_join_menu_->mode(0,can_join_tables ? 0 : FL_MENU_INACTIVE);
        if(can_join_tables) table_join_menu_->activate(); else table_join_menu_->deactivate();
    }
#endif
    if (recovery_) {
        const auto revision = recovery_->saved_revision();
        message += " | " + presentation_.tr(revision && *revision == state->revision ? "Recovered locally" : "Saving recovery...");
        if (!recovery_->error().empty()) message += " | " + recovery_->error();
    }
    if (!recovery_note_.empty()) message += " | " + recovery_note_;
    if (!docx_note_.empty()) message += " | " + docx_note_;
    update_title();
    status_->copy_label(message.c_str());
    status_->redraw();
#ifdef TYPELIOR_PAGED_PREVIEW
    const auto range=active_->editor().selection();
    status_collapsed_=range.first.position.paragraph==range.last.position.paragraph && range.first.position.byte_offset==range.last.position.byte_offset && !active_->table_selection() && !active_->editor().block_selection();
    status_view_=active_;status_paragraph_=selected;status_character_=active_->editor().insertion_style();
    status_undo_=document_->can_undo();status_redo_=document_->can_redo();
#endif
}

// Notifications run after ranges and document are published. Allocation failure
// in the optional status text must not escape the engine's noexcept callback.
void Application::changed(void* context, const Change& change) noexcept {
    try {
        auto* application = static_cast<Application*>(context);
        if (change.document_replaced) {
            // Replacement Undo/Redo may restore another file's content. Require
            // Save As; a successful Open associates its new path after publication.
            application->docx_path_.clear();
            application->docx_saved_revision_ = 0;
            application->docx_note_.clear();
            application->update_docx_menu();
        }
        // Controlled inline text cannot change style definitions or usage counts.
        if(change.inline_text && application->pane_revision_==change.before->revision) application->pane_revision_=change.after->revision;
#ifdef TYPELIOR_PAGED_PREVIEW
        if(change.inline_text) {
            // The originating view reports its settled caret after the command.
            // Keep the title immediate; unchanged chrome/status uses normal poll.
            application->inline_status_pending_=true;application->update_title();return;
        }
#endif
        application->status();
    }
    catch (...) { /* The committed document remains usable without a status refresh. */ }
}

// All entry points share transaction/undo authority; app callbacks own error UI.
void Application::execute(Command command) {
    try {
        if(command>=list_bullets && command<=list_continue) {
#ifdef TYPELIOR_PAGED_PREVIEW
            numbering_command(command);
#endif
            return;
        }
        if (command == toggle_ribbon) { ribbon_->collapsed(!ribbon_->collapsed()); return; }
        if (command == toggle_formatting_marks) {
#ifdef TYPELIOR_PAGED_PREVIEW
            formatting_marks_=!formatting_marks_;
            left_->formatting_marks(formatting_marks_);
            for(auto& extra:extra_windows_) extra.view->formatting_marks(formatting_marks_);
            if(preferences_) { preferences_->set("formattingMarks",int(formatting_marks_)); preferences_->flush(); }
            status();
#endif
            return;
        }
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
        if(command>=table_style_set && command<=table_style_columns) {
            if(!active_->editable()) return;
            const auto state=document_->snapshot(); const auto& owner=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
            if(owner.kind!=StoryKind::table_cell) return;
            const auto id=owner.owner; auto props=find_table(*state,id).properties;
            switch(command) {
            case table_style_set: props.style=static_cast<TableStyle>(table_style_choice_->value()); break;
            case table_style_header: props.header_row=!props.header_row; break;
            case table_style_total: props.total_row=!props.total_row; break;
            case table_style_first: props.first_column=!props.first_column; break;
            case table_style_last: props.last_column=!props.last_column; break;
            case table_style_rows: props.banded_rows=!props.banded_rows; break;
            case table_style_columns: props.banded_columns=!props.banded_columns; break;
            default: break;
            }
            document_->edit(state->revision,"Table style",[&](Edit& edit) { edit.set_table_properties(id,props); }); active_->focus_editor(); return;
        }
        if(command==table_select_menu || command==table_delete_menu) {
            if(command==table_delete_menu && !active_->editable()) return;
            auto* menu=command==table_select_menu ? table_select_menu_ : table_delete_menu_;
            if(menu && menu->active_r()) menu->popup();
            return;
        }
        if (command == zoom_in) { active_->zoom(std::min(4., active_->zoom() * 1.1)); active_->focus_editor(); return; }
        if (command == zoom_out) { active_->zoom(std::max(.25, active_->zoom() / 1.1)); active_->focus_editor(); return; }
        if (command == fit_width) { active_->fit_width(); active_->focus_editor(); return; }
        if (command == new_shared_window) { new_window(); return; }
        if (command == toggle_dark) { theme(!dark_); status(); return; }
        if (command == table_insert || command == table_picker) {
            if(!active_->editable()) return;
            if(command==table_picker) { open_table_picker(); return; }
            table_dimensions_dialog();
            return;
        }
        if (command == table_remove) { active_->remove_table(); active_->focus_editor(); return; }
        if(command==cells_merge) {
            const auto range=active_->table_selection(); if(!range) return;
            Document validation(document_->checkpoint());
            validation.edit("Merge preflight",[&](Edit& edit) { edit.merge_table_cells(range->table,{range->row,range->column,range->rows,range->columns}); });
            (void)layout_document(validation.snapshot(),typelior::font_catalog().bindings());
            active_->merge_cells(); active_->focus_editor(); return;
        }
        if(command==cells_split) { split_cell_dialog(); return; }
        if(command==cell_top || command==cell_middle || command==cell_bottom) {
            active_->align_cells_vertically(command==cell_top ? CellVerticalAlignment::top : command==cell_middle ? CellVerticalAlignment::center : CellVerticalAlignment::bottom);
            active_->focus_editor(); return;
        }
        if(command==table_split || command==tables_join) {
            const auto state=document_->snapshot();
            const auto& owner=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
            if(owner.kind!=StoryKind::table_cell) throw std::invalid_argument("Place the caret inside a table");
            const auto range=active_->table_selection();
            const auto row=range ? range->row : table_cell_address(find_table(*state,owner.owner),owner.id)->row;
            Document validation({state,document_->checkpoint().next_id});
            validation.edit("Table structure preflight",[&](Edit& edit) {
                if(command==table_split) edit.split_table(owner.owner,row); else edit.join_tables(owner.owner);
            });
            (void)layout_document(validation.snapshot(),typelior::font_catalog().bindings());
            if(command==table_split) active_->split_table(); else active_->join_table();
            active_->focus_editor(); return;
        }
        if(command==clear_cells) {
            if(!active_->table_selection()) active_->select_table(TableSelectionKind::cells);
            active_->insert_text(""); active_->focus_editor(); return;
        }
        if(command==table_properties || command==row_height_settings || command==header_rows_settings || command==cell_properties) { table_properties_dialog(command==row_height_settings || command==header_rows_settings ? 1 : command==cell_properties ? 2 : 0); return; }
        if(command==table_appearance) { table_appearance_dialog(); return; }
        if(command==table_border_apply) {apply_table_borders();return;}
        if(command==table_fill_set) {apply_table_shading();return;}
        if(command==fit_contents || command==fit_window) { active_->auto_fit_table(command==fit_contents); active_->focus_editor(); return; }
        if(command==distribute_rows) { active_->distribute_rows(); active_->focus_editor(); return; }
        if(command==select_cell || command==select_row || command==select_column || command==select_table_all) {
            active_->select_table(command==select_cell ? TableSelectionKind::cells : command==select_row ? TableSelectionKind::rows : command==select_column ? TableSelectionKind::columns : TableSelectionKind::table);
            active_->focus_editor(); return;
        }
        if(command==distribute_columns || command==fixed_columns) {
            if(!active_->editable()) return;
            const auto geometry=active_->layout(); if(!geometry) return;
            const auto state=document_->snapshot(); const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
            const auto& table=find_table(*state,cell.owner); std::vector<Twips> widths(table.columns,0);
            double extent=0; for(const auto& page:geometry->pages) for(const auto& box:page.cells) if(box.table==table.id && box.row==0) extent+=box.width;
            const auto resolved=table_column_widths(*state,table.id,extent);
            for(std::size_t c=0;c<table.columns;++c) widths[c]=static_cast<Twips>(std::llround(resolved[c]));
            const auto grid=active_->table_selection(); const auto begin=grid ? grid->column : 0, count=grid ? grid->columns : table.columns;
            if(command==fixed_columns) {
                auto props=table.properties; props.relative_width=0;
                document_->edit("Fixed table width",[&](Edit& edit) { edit.set_table_properties(table.id,props); edit.set_table_column_widths(table.id,widths); }); active_->focus_editor(); return;
            }
            std::int64_t total=0; for(auto c=begin;c<begin+count;++c) total+=widths[c];
            for(auto c=begin;c<begin+count;++c) widths[c]=static_cast<Twips>(total/count+(c-begin<total%count ? 1 : 0));
            active_->set_table_column_widths(table.id,widths); return;
        }
        if(command==automatic_columns) {
            if(!active_->editable()) return;
            const auto state=document_->snapshot();
            const auto& cell=find_story(*state,paragraph_story(*state,active_->selected_paragraph()));
            if(cell.kind!=StoryKind::table_cell) throw std::invalid_argument("Place the caret inside a table");
            const auto& table=find_table(*state,cell.owner); auto props=table.properties; props.relative_width=0;
            document_->edit("Automatic table width",[&](Edit& edit) { edit.set_table_properties(table.id,props); edit.set_table_column_widths(table.id,{}); }); active_->focus_editor(); return;
        }
        if (command == row_remove) { active_->remove_table_row(); active_->focus_editor(); return; }
        if (command == column_remove) { active_->remove_table_column(); active_->focus_editor(); return; }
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
            typelior::change_indent_to(*document_, format_targets(), command == indent_more ? 180 : -180);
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
        targets = format_targets();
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
#ifdef TYPELIOR_PAGED_PREVIEW
    app.update_table_toolbar();
#endif
    try { app.status(); } catch (...) { /* A status allocation does not stop recovery. */ }
    // This observes current state, so missed intervals require no catch-up work.
    Fl::add_timeout(.25, poll, context);
}

// Normal startup does not construct test input filters or execute fixture actions.
int Application::run(const char* capture) {
    if(smoke_) return run_smoke(capture);
    window_.show();
    if(start_maximized_) window_.maximize();
    return Fl::run();
}

// Startup failures are reported before returning a nonzero status to CTest/shell.
int main(int argc, char** argv) {
    try {
#ifdef TYPELIOR_TEST_CAPTURE
#ifdef TYPELIOR_PAGED_PREVIEW
        if(argc==4 && std::string_view(argv[1])=="--split-probe") {
            const auto output=utf8_path(argv[3]);
            if(std::filesystem::exists(output)) throw std::invalid_argument("Choose a fresh split probe directory");
            std::filesystem::create_directories(output);
            typelior::use_system_fonts(true);FLTK_Css::use_flat_scheme();
            Application application(true,output/"recovery.sqlite");
            return application.split_probe(utf8_path(argv[2]),output);
        }
        if((argc==4 || argc==5) && std::string_view(argv[1])=="--typing-probe") {
            const auto output=utf8_path(argv[3]);
            if(std::filesystem::exists(output)) throw std::invalid_argument("Choose a fresh typing probe directory");
            std::filesystem::create_directories(output);
            typelior::use_system_fonts(true);FLTK_Css::use_flat_scheme();
            std::size_t samples=0;
            if(argc==5) {
                const std::string_view count(argv[4]);const auto parsed=std::from_chars(count.data(),count.data()+count.size(),samples);
                if(parsed.ec!=std::errc{} || parsed.ptr!=count.data()+count.size() || samples<1000 || samples>1000000) throw std::invalid_argument("Typing sample count must be 1000..1000000");
            }
            Application application(true,output/"recovery.sqlite");
            return application.typing_probe(utf8_path(argv[2]),output,samples);
        }
        if (argc == 2 && std::string_view(argv[1]) == "--docx-smoke") {
            typelior::use_system_fonts(false);
            FLTK_Css::use_flat_scheme();
            Application application(true);
            return application.docx_test();
        }
#endif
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
        return application.run(argc == 3 ? argv[2] : nullptr);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
