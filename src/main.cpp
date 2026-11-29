// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/view.h>
#include "recovery.h"
#include "presentation.h"
#include <cstdlib>
#include <filesystem>
#ifdef TYPELIOR_PAGED_PREVIEW
#include <fltk_writer/paged_view.h>
#include "fonts.h"
#endif
#include <chrono>
#include <cmath>
#include <algorithm>
#include <charconv>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Double_Window.H>
#include <fltk_toolbar_svg.h>
#include <fltk_ribbon/ribbon.h>
#include "ribbon_icons.h"
#include <FL/Fl_Menu_Bar.H>
#include <FL/fl_ask.H>
#include <FL/fl_utf8.h>
#ifdef TYPELIOR_TEST_CAPTURE
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#endif
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <sstream>

using namespace fltk_writer;

// FLTK environment values and argv are UTF-8; preserve them as Windows Unicode paths.
std::filesystem::path utf8_path(const char* value) {
    const std::string_view text(value);
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

// Return same-story paragraphs touched by a logical range, in authored block order.
// Reversed selections work; an end at the next paragraph's start excludes it.
// A caret still targets its paragraph. Unsupported nonparagraph blocks reject.
static std::vector<ParagraphId> selected_paragraphs(const Snapshot& state, TextRange range) {
    const auto owner = paragraph_story(*state, range.first.position.paragraph);
    if (owner != paragraph_story(*state, range.last.position.paragraph)) throw std::invalid_argument("Selection cannot cross stories/cells");
    const auto& blocks = find_story(*state, owner).blocks;
    auto locate = [&](Position at) {
        return std::find(blocks.begin(), blocks.end(), Block{BlockKind::paragraph, at.paragraph});
    };
    auto first = locate(range.first.position), last = locate(range.last.position);
    if (first == blocks.end() || last == blocks.end()) throw std::invalid_argument("Selection is outside the text story");
    if (first > last || (first == last && range.first.position.byte_offset > range.last.position.byte_offset)) {
        std::swap(first, last); std::swap(range.first, range.last);
    }
    if (first != last && range.last.position.byte_offset == 0) --last;
    std::vector<ParagraphId> result;
    for (auto block = first; block <= last; ++block) {
        if (block->kind != BlockKind::paragraph) throw std::invalid_argument("Paragraph formatting cannot cross tables");
        result.push_back(block->id);
    }
    return result;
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
        while (!action) Fl::wait();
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
    ~Application() { Fl::remove_timeout(poll, this); }
    int run(bool smoke, const char* capture);
private:
    enum Command { append, prefix, bold, italic, larger, smaller, align_left, align_center, align_right, align_justify, undo, redo, copy, cut, paste, all, table_insert, table_remove, row_above, row_below, column_left, column_right, zoom_in, zoom_out, fit_width, new_shared_window, toggle_dark, toggle_ribbon, focus_ribbon };
    static void poll(void* context);
    void theme(bool dark);
    void retranslate();
    void layout_chrome();
#ifdef TYPELIOR_PAGED_PREVIEW
    void new_window();
    void insert_table(std::size_t rows, std::size_t columns);
#endif
    void execute(Command command);
    void selection();
    void status();
    void close();
    static void changed(void* context, const Change&) noexcept;
    std::shared_ptr<Document> document_ = std::make_shared<Document>();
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
    typelior::Presentation presentation_;
    std::vector<std::pair<Fl_Widget*, std::string>> label_ids_;
    std::vector<std::pair<int, std::string>> menu_ids_;
    Fl_Menu_Bar* menu_ = nullptr;
    bool dark_ = false;
    fltk_ribbon::Ribbon* ribbon_ = nullptr;
    fltk_ribbon::Page* table_page_ = nullptr;
    Fl_Box* font_status_ = nullptr;
    std::vector<std::pair<Fl_Widget*, Command>> command_buttons_;
    std::vector<std::pair<Fl_Button*, Alignment>> alignment_buttons_;
    Fl_Button* bold_button_ = nullptr;
    Fl_Button* italic_button_ = nullptr;
    std::string command_text_ = "New text ";
    Fl_Box* status_ = nullptr;
    std::optional<LiveRange> range_;
    std::unique_ptr<typelior::RecoveryStore> recovery_;
    std::string recovery_note_;
    std::filesystem::path recovery_path_;
    Connection connection_; // Disconnect before widgets/context are destroyed.
};

// Synthetic content is disposable; app commands always use Document::edit.
Application::Application(bool smoke, std::filesystem::path recovery_override) {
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
    auto button = [&](fltk_ribbon::Group& group, const char* label, Command command,
                      int x, int y, int width, int height, const char* icon = nullptr) -> Fl_Button* {
        auto* widget = new fltk_toolbar::SvgButton(0, 0, 1, 1, label);
        group.add_control(*widget, x, y, width, height);
        if (icon) { widget->svg(icon, 28); widget->align(FL_ALIGN_INSIDE | FL_ALIGN_IMAGE_OVER_TEXT); }
        command_buttons_.push_back({widget, command});
        widget->callback([](Fl_Widget* source, void* context) {
            auto& app = *static_cast<Application*>(context);
            for (const auto& [widget, command] : app.command_buttons_)
                if (widget == source) { app.execute(command); return; }
        }, this);
        return widget;
    };
    auto& home = ribbon_->add_page("&Home");
    auto& history = home.add_group("History", 96);
    button(history, "Undo", undo, 0, 0, 80, 32);
    button(history, "Redo", redo, 0, 38, 80, 32);
#ifdef TYPELIOR_PAGED_PREVIEW
    auto& clipboard = home.add_group("Clipboard", 158);
    button(clipboard, "Paste", paste, 0, 0, 66, 72, typelior::icons::paste);
    button(clipboard, "Cut", cut, 72, 0, 70, 32);
    button(clipboard, "Copy", copy, 72, 38, 70, 32);
#endif
    auto& font = home.add_group("Font", 224);
    font_status_ = new Fl_Box(0, 0, 1, 1);
    font_status_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    font.add_control(*font_status_, 0, 0, 208, 30);
    bold_button_ = button(font, "B", bold, 0, 38, 40, 32);
    bold_button_->type(FL_TOGGLE_BUTTON); bold_button_->labelfont(FL_HELVETICA_BOLD);
    bold_button_->tooltip("Whole-paragraph bold");
    italic_button_ = button(font, "I", italic, 46, 38, 40, 32);
    italic_button_->type(FL_TOGGLE_BUTTON); italic_button_->labelfont(FL_HELVETICA_ITALIC);
    italic_button_->tooltip("Whole-paragraph italic");
    button(font, "A-", smaller, 92, 38, 48, 32);
    button(font, "A+", larger, 146, 38, 48, 32);
    auto& paragraph = home.add_group("Paragraph", 270);
    int align_index = 0;
    for (const auto& item : {std::pair{align_left, Alignment::left}, {align_center, Alignment::center},
                            {align_right, Alignment::right}, {align_justify, Alignment::justified}}) {
        const char* label = item.first == align_left ? "Left" : item.first == align_center ? "Center" : item.first == align_right ? "Right" : "Justify";
        auto* widget = button(paragraph, label, item.first, (align_index % 2) * 128, (align_index / 2) * 38, 122, 32);
        widget->type(FL_TOGGLE_BUTTON);
        alignment_buttons_.push_back({widget, item.second}); ++align_index;
    }
#ifdef TYPELIOR_PAGED_PREVIEW
    auto& insert_page = ribbon_->add_page("&Insert");
    auto& tables = insert_page.add_group("Tables", 156);
    button(tables, "Table...", table_insert, 0, 0, 138, 72, typelior::icons::table);
    auto& view_page = ribbon_->add_page("&View");
    auto& zoom = view_page.add_group("Zoom", 216);
    button(zoom, "Zoom in", zoom_in, 0, 0, 96, 32);
    button(zoom, "Zoom out", zoom_out, 102, 0, 96, 32);
    button(zoom, "Fit width", fit_width, 0, 38, 198, 32);
    auto& workspace = view_page.add_group("Workspace", 228);
    button(workspace, "New window", new_shared_window, 0, 0, 210, 32);
    button(workspace, "Dark workspace", toggle_dark, 0, 38, 210, 32)->type(FL_TOGGLE_BUTTON);
    table_page_ = &ribbon_->add_page("Table &tools");
    auto& table_actions = table_page_->add_group("Table", 168);
    button(table_actions, "Delete table", table_remove, 0, 0, 150, 72, typelior::icons::remove_table);
    auto& rows = table_page_->add_group("Rows", 186);
    button(rows, "Insert above", row_above, 0, 0, 168, 32);
    button(rows, "Insert below", row_below, 0, 38, 168, 32);
    auto& columns = table_page_->add_group("Columns", 186);
    button(columns, "Insert left", column_left, 0, 0, 168, 32);
    button(columns, "Insert right", column_right, 0, 38, 168, 32);
    ribbon_->available(*table_page_, false);
#endif
    menu->add("&View/Collapse &ribbon", FL_CTRL + FL_F + 1, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(toggle_ribbon); }, this);
    menu->add("&View/Focus ribbon", FL_F + 6, [](Fl_Widget*, void* p) { static_cast<Application*>(p)->execute(focus_ribbon); }, this);
#ifdef TYPELIOR_PAGED_PREVIEW
    session_ = std::make_shared<LayoutSession>(document_, preview_fonts());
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
    status_ = new Fl_Box(12, 736, 1076, 28);
    status_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    auto* notice = new Fl_Box(12, 766, 1076, 24,
#ifdef TYPELIOR_PAGED_PREVIEW
        "Enter: paragraph  |  Shift+Enter: line break  |  Ctrl+wheel: zoom  |  Automatic local recovery  |  DOCX IO follows later"
#else
        "Diagnostic mode: use the paragraph formatting toolbar. Direct typing requires the paginated view."
#endif
        );
    notice->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    window_.end();
    window_.resizable(left_);
    window_.size_range(600, 450);
    window_.callback([](Fl_Widget*, void* p) { static_cast<Application*>(p)->close(); }, this);
    selection();
    connection_ = document_->observe(changed, this);
    for (int i = 0; i < menu_->size(); ++i)
        if (menu_->text(i)) menu_ids_.push_back({i, menu_->text(i)});
    auto labels = [&](auto& self, Fl_Group& group) -> void {
        for (int i = 0; i < group.children(); ++i) {
            auto* child = group.child(i);
            if (child != status_ && child != font_status_ && child->label() && *child->label()) label_ids_.push_back({child, child->label()});
            if (auto* nested = dynamic_cast<Fl_Group*>(child); nested && child != left_) self(self, *nested);
        }
    };
    labels(labels, window_);
    retranslate(); theme(false);
    if (!smoke || !recovery_override.empty()) {
        recovery_ = std::make_unique<typelior::RecoveryStore>(recovery_path, document_, recovery_sequence);
        Fl::add_timeout(.25, poll, this);
    }
}

// UI-only theme changes never enter the document, font plan or layout session.
void Application::theme(bool dark) {
    presentation_.apply(window_, dark); dark_ = dark;
    bold_button_->labelfont(FL_HELVETICA_BOLD);
    italic_button_->labelfont(FL_HELVETICA_ITALIC);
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
    for (const auto& [index, id] : menu_ids_) menu_->replace(index, presentation_.tr(id).c_str());
#ifdef TYPELIOR_PAGED_PREVIEW
    left_->pending_label(presentation_.tr("Laying out document..."));
    for (auto& extra : extra_windows_) extra.view->pending_label(presentation_.tr("Laying out document..."));
#endif
    ribbon_->layout();
    window_.redraw();
}

// Collapse/expand changes only chrome geometry; page selection does not resize
// an unchanged editor or request a full document repaint.
void Application::layout_chrome() {
    if (!left_ || !status_) return;
    const int top = ribbon_->y() + ribbon_->h();
    const int height = std::max(1, status_->y() - top - 2);
    if (left_->y() == top && left_->h() == height) return;
    left_->resize(0, top, window_.w(), height);
    window_.init_sizes(); window_.redraw();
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
        app.active_ = static_cast<Fl_Paged_Writer_View*>(widget); app.status();
    }, this);
    window->callback([](Fl_Widget* widget, void* context) {
        auto& app = *static_cast<Application*>(context);
        const auto item = std::find_if(app.extra_windows_.begin(), app.extra_windows_.end(),
            [widget](const auto& extra) { return extra.window.get() == widget; });
        if (item != app.extra_windows_.end()) {
            if (app.active_ == item->view) app.active_ = app.left_;
            auto* closing = item->window.release(); app.extra_windows_.erase(item);
            Fl::delete_widget(closing);
        }
    }, this);
    presentation_.apply(*window, dark_); view->dark_workspace(dark_);
    view->pending_label(presentation_.tr("Laying out document..."));
    window->show();
    extra_windows_.push_back({std::move(window), view});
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
    } catch (const std::exception& error) { fl_alert("%s", error.what()); }
}

// Surface authored formatting and tracked selection metadata. The status text
// never substitutes for canonical page geometry in either view mode.
void Application::status() {
    const auto state = document_->snapshot();
    std::string message = "Revision " + std::to_string(state->revision) +
        " | Paragraphs " + std::to_string(state->paragraphs.size());
#ifdef TYPELIOR_PAGED_PREVIEW
    const auto selected = active_->selected_paragraph();
#else
    const auto selected = left_->selected_paragraph();
#endif
    for (const auto& p : state->paragraphs) {
        if (p->id != selected) continue;
        std::ostringstream size;
        size << p->style.character.size / 20.;
        message += " | " + p->style.character.family + " " + size.str() + " pt";
        font_status_->copy_label((p->style.character.family + "  " + size.str() + " pt").c_str());
        bold_button_->value(p->style.character.bold);
        italic_button_->value(p->style.character.italic);
        for (const auto& [widget, alignment] : alignment_buttons_) widget->value(p->style.layout.alignment == alignment);
        break;
    }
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
        const bool alignment = command == align_left || command == align_center || command == align_right || command == align_justify;
        std::vector<ParagraphId> targets{id};
#ifdef TYPELIOR_PAGED_PREVIEW
        if (alignment) targets = selected_paragraphs(document_->snapshot(), active_->selection());
#endif
        std::sort(targets.begin(), targets.end());
        document_->edit(command == append || command == prefix ? "Insert text" : "Paragraph formatting", [&](Edit& edit) {
            if (command == append) edit.append_paragraph(command_text_);
            else if (command == prefix) edit.insert({id, 0}, command_text_);
            else {
                for (const auto& p : document_->snapshot()->paragraphs) {
                    if (!std::binary_search(targets.begin(), targets.end(), p->id)) continue;
                    auto style = p->style;
                    if (command == bold) style.character.bold = !style.character.bold;
                    if (command == italic) style.character.italic = !style.character.italic;
                    if (command == larger) style.character.size = std::min<Twips>(4000, style.character.size + 20);
                    if (command == smaller) style.character.size = std::max<Twips>(100, style.character.size - 20);
                    if (command == align_left) style.layout.alignment = Alignment::left;
                    if (command == align_center) style.layout.alignment = Alignment::center;
                    if (command == align_right) style.layout.alignment = Alignment::right;
                    if (command == align_justify) style.layout.alignment = Alignment::justified;
                    if (command == bold || command == italic || command == larger || command == smaller)
                        style.character_origin = StyleOrigin::direct;
                    if (alignment) style.layout_origin = StyleOrigin::direct;
                    edit.set_style(p->id, style);
                }
            }
        });
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->focus_editor();
#endif
    } catch (const std::exception& error) { fl_alert("%s", error.what()); }
}

// Close is the explicit durable boundary. Failed flush keeps the document open.
void Application::close() {
    if (recovery_) {
        try { recovery_->flush(); }
        catch (const std::exception& error) { fl_alert("%s", error.what()); return; }
    } else if (document_->can_undo() && fl_choice("Discard unsaved preview changes?", "Cancel", "Discard", nullptr) != 1) return;
    window_.hide();
#ifdef TYPELIOR_PAGED_PREVIEW
    for (auto& extra : extra_windows_) extra.window->hide();
#endif
}

void Application::poll(void* context) {
    auto& app = *static_cast<Application*>(context);
    try { app.status(); } catch (...) { /* A status allocation does not stop recovery. */ }
    Fl::repeat_timeout(.25, poll, context);
}

// The smoke path invokes actual UI callbacks, checks their published effects and
// closes automatically. It does not read/write documents or user preferences.
int Application::run(bool smoke, const char* capture) {
#ifndef TYPELIOR_TEST_CAPTURE
    (void)capture;
#endif
    window_.show();
    if (smoke) {
        const auto initial = document_->snapshot();
        execute(append);
        if (document_->snapshot()->paragraphs.size() != initial->paragraphs.size() + 1)
            throw std::runtime_error("Append command did not commit");
        execute(prefix);
        bold_button_->do_callback();
        if (!document_->snapshot()->paragraphs[0]->style.character.bold)
            throw std::runtime_error("Bold command did not commit");
        execute(undo);
        if (document_->snapshot()->paragraphs[0]->style.character.bold)
            throw std::runtime_error("Undo did not restore formatting");
        execute(redo);
        if (!document_->snapshot()->paragraphs[0]->style.character.bold)
            throw std::runtime_error("Redo did not restore formatting");
#ifdef TYPELIOR_PAGED_PREVIEW
        auto wait_layout = [&] {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while (!session_->result() && session_->error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.01);
            left_->refresh();
            if (!left_->layout()) throw std::runtime_error("Application layout did not finish: " + session_->error());
        };
        wait_layout();
        if (!left_->layout() || left_->layout()->pages.size() < 2)
            throw std::runtime_error("Paginated preview did not publish shared current layout: " + session_->error());
        const auto ribbon_snapshot = document_->snapshot();
        const int expanded_top = left_->y();
        if (ribbon_->available(*table_page_)) throw std::runtime_error("Table context is shown outside a cell");
        execute(toggle_ribbon); execute(focus_ribbon);
        if (!ribbon_->collapsed() || left_->y() >= expanded_top || Fl::focus() != &ribbon_->tabs())
            throw std::runtime_error("Ribbon collapse/focus did not reach the actual workspace");
        execute(toggle_ribbon);
        if (left_->y() != expanded_top || document_->snapshot() != ribbon_snapshot)
            throw std::runtime_error("Ribbon geometry changed document state or failed to expand");
        const auto second = find_story(*document_->snapshot(), body_story).blocks[1].id;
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
        left_->select({{{second, 0}}, {{1, 0}}});
        alignment_buttons_[2].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::right ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::center)
            throw std::runtime_error("Alignment mishandled reversed paragraph-start boundary");
        execute(undo); execute(undo);
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::left ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::left)
            throw std::runtime_error("Multi-paragraph alignment did not undo atomically");
        wait_layout(); left_->select({{{second, 5}}, {{1, 0}}});
        alignment_buttons_[3].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::justified ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::justified)
            throw std::runtime_error("Justify toolbar did not format all selected paragraphs");
        execute(undo); wait_layout(); left_->select({{{1, 0}}, {{1, 0}}});
        const auto geometry = session_->result();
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
        extra_windows_[0].window->do_callback(); Fl::check();
        if (!extra_windows_.empty()) throw std::runtime_error("Secondary window ownership was not released");
        if (session_->result() != geometry) throw std::runtime_error("UI theme changed authored layout");
        presentation_.translator([](std::string_view id) {
            if (id == "Undo") return std::string("Ongedaan maken");
            if (id == "&Home") return std::string("&Start");
            return std::string(id);
        });
        retranslate();
        bool translated = false;
        for (const auto& [widget, id] : label_ids_)
            if (id == "Undo" && std::string_view(widget->label()) == "Ongedaan maken") translated = true;
        if (!translated) throw std::runtime_error("Runtime host translation did not refresh labels");
        if (std::string(ribbon_->selected()->label()) != "&Start") throw std::runtime_error("Ribbon tab translation did not refresh");
        presentation_.translator({}); retranslate();
        const auto fonts = preview_fonts();
        const auto& actual = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        const auto& expected = fonts[1].faces[0]; // Real bold face, not synthetic bold.
        if (actual.bytes().size() != expected.bytes().size() ||
            !std::equal(actual.bytes().begin(), actual.bytes().end(), expected.bytes().begin()))
            throw std::runtime_error("Bold command did not reach canonical glyph font");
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
        Fl::add_timeout(0.2, [](void* p) { static_cast<Fl_Double_Window*>(p)->hide(); }, &window_);
    }
    return Fl::run();
}

// Test-only callers supply an isolated path. This exercises actual startup,
// automatic storage and restart without reading normal user recovery files.
int Application::recovery_test() {
    if (!recovery_) throw std::logic_error("Recovery test requires an explicit store");
    document_->edit("Application recovery test", [](Edit& edit) { edit.insert({1, 0}, "Persisted caf\xC3\xA9. "); });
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
        if (argc == 3 && std::string_view(argv[1]) == "--recovery-smoke") {
            Application application(true, utf8_path(argv[2]));
            return application.recovery_test();
        }
#endif
        int maximum_arguments = 2;
#ifdef TYPELIOR_TEST_CAPTURE
        maximum_arguments = 3;
#endif
        if (argc > maximum_arguments || (argc >= 2 && std::string_view(argv[1]) != "--smoke")) {
            std::cerr << "Usage: typelior [--smoke]\n";
            return 2;
        }
        Fl::scheme("gtk+");
        Application application(argc >= 2);
        return application.run(argc >= 2, argc == 3 ? argv[2] : nullptr);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
