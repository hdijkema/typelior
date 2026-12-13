// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "presentation.h"
#include "formatting.h"
#include "style_pane.h"
#include "style_preview.h"
#include "docx_files.h"
#include <unordered_map>
#include <fltk_writer/view.h>
#ifdef TYPELIOR_PAGED_PREVIEW
#include <fltk_writer/paged_view.h>
#endif
#include <FL/Fl_Double_Window.H>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
class Fl_Box;
class Fl_Button;
class Fl_Font_Chooser;
class Fl_Input_Choice;
class Fl_Choice;
class Fl_Menu_Bar;
class Fl_Menu_;
struct Fl_Menu_Item;
class Fl_Menu_Button;
class Fl_Preferences;
class Fl_Widget_Tracker;
namespace fltk_ribbon { class Ribbon; class Page; class Group; class Gallery; class GalleryItem; }
namespace fltk_toolbar { class SvgButton; }
namespace fltk_colorchooser { class Button; }
namespace fltk_dock { class Host; class Panel; }
namespace typelior { class RecoveryStore; }
namespace fltk_utils { class SizeMenu; class ModelessPopup; }

// FLTK argv/environment text is UTF-8; this keeps Windows paths Unicode (main.cpp).
std::filesystem::path utf8_path(const char* value);

// goal: Host writer's public engine/widget APIs in the first Typelior preview.
// pre: Construct/run/destroy on the FLTK owner thread; tests supply isolated storage.
// result: Shared document inspection and commands, with independent view selection.
// internals: Window owns widgets; scoped observer refreshes status after commits.
//            turjan::LiveRange is transient selection metadata, never a second text model.
class Application {
public:
    explicit Application(bool smoke, std::filesystem::path recovery_override = {});
    int recovery_test();
#if defined(TYPELIOR_TEST_CAPTURE) && defined(TYPELIOR_PAGED_PREVIEW)
    int typing_probe(const std::filesystem::path& input,const std::filesystem::path& output,std::size_t samples=0); // Owned event-to-flush proof, explicit isolated recovery.
    int split_probe(const std::filesystem::path& input,const std::filesystem::path& output); // Owned modal OK-to-flush proof, explicit isolated recovery.
    int docx_test(); // Isolated native DOCX/history qualification, no user state.
#endif
    ~Application();
    int run(const char* capture=nullptr);
private:
    int run_smoke(const char* capture);
    enum Command { append, prefix, underline, underline_none, underline_single, underline_double, strike, superscript, subscript, font_ink, font_highlight, clear_font, case_upper, case_lower, case_toggle, bold, italic, larger, smaller, align_left, align_center, align_right, align_justify, indent_less, indent_more, paragraph_settings, undo, redo, copy, cut, paste, all, table_insert, table_picker, table_remove, row_above, row_below, column_left, column_right, row_remove, column_remove, automatic_columns, select_cell, select_row, select_column, select_table_all, table_select_menu, table_delete_menu, table_properties, table_style_set, table_style_header, table_style_total, table_style_first, table_style_last, table_style_rows, table_style_columns, row_height_settings, header_rows_settings, distribute_columns, distribute_rows, fit_contents, fit_window, fixed_columns, cell_properties, table_appearance, table_border_apply, table_fill_set, clear_cells, cells_merge, cells_split, cell_top, cell_middle, cell_bottom, table_split, tables_join, zoom_in, zoom_out, fit_width, new_shared_window, toggle_dark, toggle_formatting_marks, toggle_ribbon, focus_ribbon, list_bullets, list_numbered, list_none, list_restart, list_continue };
    static void poll(void* context);
    void theme(bool dark);
    void retranslate();
    void language(std::string_view tag);
    void layout_chrome();
    turjan::TextRange format_range() const;
    typelior::ParagraphFormat format_values() const;
    std::vector<turjan::ParagraphId> format_targets() const;
    void formatting(const typelior::ParagraphFormatPatch& patch);
    void choose_font();
    void choose_size();
    void apply_color(bool highlight,std::uint32_t color);
    void font_dialog();
    void choose_style(typelior::ParagraphPreset preset);
    void paragraph_dialog();
#ifdef TYPELIOR_PAGED_PREVIEW
    void hyperlink_dialog();
    void content_control_dialog(turjan::FieldId id);
    void numbering_command(Command command);
#ifdef TYPELIOR_TEST_CAPTURE
    void test_hyperlinks();
    void test_content_controls();
    void test_numbering();
    void test_ligatures();
#endif
    void remove_hyperlink();
    void open_hyperlink(std::string target);
    void configure_content_context(fltk_writer::Fl_Paged_Writer_View&);
#endif
    void manage_styles(std::string key = {},bool create = false);
    void show_styles();
    void refresh_style_pane();
    void queue_style(typelior::StyleCommand command,std::string key);
    void style_action(typelior::StyleCommand command,const std::string& key);
    static void style_dispatch(void* context);
    fltk_ribbon::GalleryItem* gallery_item(const std::string& key) const;
    void sync_font_resources();
    void refresh_style_previews();
    void test_table_selection(const char* capture);
    void test_table_resizing(const char* capture); // Synthetic native drag/revision checks.
    void test_style_gallery(); // Synthetic native smoke only; never called by normal startup.
    // File menu: DOCX workflows (docx_actions.cpp). The dialogs only choose a path
    // and confirm; load/store hold the logic so tests call them with explicit policies.
    void open_docx_dialog();
    void save_docx_file(bool choose_path);
    bool load_docx(const std::filesystem::path& path, const typelior::AcceptOmissions& accept);
    bool store_docx(const std::filesystem::path& path, const typelior::AcceptOmissions& accept);
    bool confirm_omissions(const std::vector<turjan::DocxIssue>& issues, bool saving);
    bool confirm_replace();
    void report_file_error(const char* headline, const std::exception& error);
    void update_title();
    void update_docx_menu();
    void remember_docx_directory();
    void test_docx_files(); // Synthetic native smoke: real files, views and layout.
#ifdef TYPELIOR_PAGED_PREVIEW
    void new_window();
    void configure_table_context(fltk_writer::Fl_Paged_Writer_View& view);
    void show_table_toolbar(fltk_writer::Fl_Paged_Writer_View&,const fltk_writer::TableContext&);
    void update_table_toolbar();
    bool table_toolbar_target();
    std::unique_ptr<fltk_utils::ModelessPopup> table_toolbar_;
    std::unique_ptr<Fl_Widget_Tracker> table_toolbar_source_;
    std::uint64_t table_toolbar_revision_=0;
    std::optional<fltk_writer::TableCellRange> table_toolbar_selection_;
    std::vector<std::pair<Fl_Widget*,Command>> table_toolbar_commands_;
    Fl_Font_Chooser* table_toolbar_font_=nullptr;
    Fl_Input_Choice* table_toolbar_size_=nullptr;
    fltk_colorchooser::Button *table_toolbar_ink_=nullptr,*table_toolbar_highlight_=nullptr;
    void table_properties_dialog(int page=0);
    void table_appearance_dialog();
    void apply_table_borders(); // Current structural range or cell; one atomic edit.
    void apply_table_shading(); // Preserve each target's pattern; change fill only.
    void split_cell_dialog();
    void insert_table(std::size_t rows, std::size_t columns);
    void create_table_picker(Fl_Button& action,fltk_ribbon::Group& group);
    void open_table_picker();
    void table_dimensions_dialog();
    void test_table_insertion(const char* capture);
    fltk_utils::SizeMenu* table_size_menu_=nullptr; // Borrowed ribbon child.
    std::uint64_t table_picker_revision_=0; // No document retention for a closed popup.
#endif
    void execute(Command command);
    void selection();
    void status();
    void close();
    void report_error(const std::exception& error);
    static void changed(void* context, const turjan::Change&) noexcept;
    std::shared_ptr<turjan::Document> document_ = std::make_shared<turjan::Document>();
    typelior::Presentation presentation_; // Outlives CSS-aware window children.
    Fl_Double_Window window_{1100, 800, "Typelior | Local document"};
#ifdef TYPELIOR_PAGED_PREVIEW
    std::shared_ptr<turjan::LayoutSession> session_;
    fltk_writer::Fl_Paged_Writer_View* left_ = nullptr;
    fltk_writer::Fl_Paged_Writer_View* active_ = nullptr;
    struct ExtraWindow { std::unique_ptr<Fl_Double_Window> window; fltk_writer::Fl_Paged_Writer_View* view; };
    std::vector<ExtraWindow> extra_windows_;
#else
    fltk_writer::Fl_Writer_View* left_ = nullptr;
#endif
    std::vector<std::pair<Fl_Widget*, std::string>> label_ids_;
    std::vector<std::pair<Fl_Widget*, std::string>> tooltip_ids_;
    std::vector<std::pair<int, std::string>> menu_ids_;
    struct MenuLabel { Fl_Menu_* menu; int index; std::string id; };
    std::vector<MenuLabel> control_menu_ids_;
    Fl_Menu_Bar* menu_ = nullptr;
    bool dark_ = false;
    bool formatting_marks_ = false;
    bool smoke_ = false;
    std::unique_ptr<Fl_Preferences> preferences_;
    bool start_maximized_ = false;
    fltk_ribbon::Ribbon* ribbon_ = nullptr;
    fltk_ribbon::Page* table_page_ = nullptr;
    fltk_ribbon::Page* table_design_page_=nullptr;
    Fl_Choice* table_style_choice_=nullptr;
    Fl_Choice* table_border_line_=nullptr;
    Fl_Choice* table_border_weight_=nullptr;
    fltk_colorchooser::Button* table_border_color_=nullptr;
    fltk_colorchooser::Button* table_fill_color_=nullptr;
    Fl_Menu_Button* table_borders_menu_=nullptr;
    int table_border_scope_=0;
    bool table_border_clear_=false;
    Fl_Menu_Button* paste_menu_ = nullptr;
    Fl_Menu_Button* table_select_menu_ = nullptr;
    Fl_Menu_Button* table_delete_menu_ = nullptr;
    Fl_Menu_Button* table_join_menu_ = nullptr;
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
    std::vector<turjan::NamedStyle> gallery_definitions_;
    bool gallery_initialized_ = false;
    struct GalleryPreview {
        std::unique_ptr<typelior::StylePreview> rendering;
        turjan::ParagraphStyle style;
        std::string caption;
        int width=0, height=0;
        float density=0;
    };
    std::unordered_map<fltk_ribbon::GalleryItem*,GalleryPreview> gallery_previews_;
    float gallery_density_=0;
    std::size_t font_generation_ = 0;
    struct Icon { fltk_toolbar::SvgButton* button; const char* markup; int size; bool color = false, highlight = false; };
    std::vector<Icon> icons_;
    std::vector<std::pair<Fl_Widget*, Command>> command_buttons_;
    std::vector<std::pair<Fl_Button*, turjan::Alignment>> alignment_buttons_;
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
#ifdef TYPELIOR_PAGED_PREVIEW
    bool inline_status_pending_=false,status_collapsed_=false,status_undo_=false,status_redo_=false;
    fltk_writer::Fl_Paged_Writer_View* status_view_=nullptr;
    turjan::ParagraphId status_paragraph_=0;
    std::optional<turjan::CharacterStyle> status_character_;
#endif
    std::optional<turjan::LiveRange> range_;
    std::unique_ptr<typelior::RecoveryStore> recovery_;
    std::string recovery_note_;
    std::filesystem::path docx_path_; // DOCX last opened or saved; empty for the local working document.
    std::uint64_t docx_saved_revision_ = 0; // Revision matching docx_path_; later revisions show an asterisk.
    std::string docx_note_; // Result of the last DOCX action, shown in the status line.
    std::string docx_directory_; // Last folder used in a file chooser (UTF-8).
    Fl_Menu_Item* save_item_ = nullptr; // Borrowed from menu_; active once a DOCX path is known.
    std::filesystem::path recovery_path_;
    turjan::Connection connection_; // Disconnect before widgets/context are destroyed.
};

