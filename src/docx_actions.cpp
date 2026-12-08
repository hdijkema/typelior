// SPDX-License-Identifier: LGPL-3.0-or-later
#include "application.h"
#include "property_dialog.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_catalog.h"
#endif
#include <FL/Fl_Box.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Preferences.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/fl_ask.H>
#include <algorithm>
#include <cctype>
#include <string>

using namespace turjan;

namespace {
std::string utf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

// A blank document has nothing to lose, so opening it needs no confirmation.
bool blank_document(const DocumentState& state) {
    return state.paragraphs.size() == 1 && state.paragraphs.front()->text.empty() && state.tables.empty();
}

std::size_t unsupported_count(const std::vector<DocxIssue>& issues) {
    return static_cast<std::size_t>(std::count_if(issues.begin(), issues.end(),
        [](const DocxIssue& issue) { return issue.kind == DocxIssueKind::unsupported; }));
}

// The chooser may return another extension; the saved package is always a DOCX.
std::filesystem::path with_docx_extension(std::filesystem::path path) {
    auto extension = utf8(path.extension());
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (extension != ".docx") path += ".docx";
    return path;
}
} // namespace

// The title shows the file and, with an asterisk, content changed since the last open/save.
void Application::update_title() {
    std::string title;
    if (docx_path_.empty()) {
        title = presentation_.tr("Typelior | Local document");
    } else {
        title = "Typelior | " + utf8(docx_path_.filename());
        if (document_->snapshot()->revision != docx_saved_revision_) title += " *";
    }
    if (title != window_.label()) window_.copy_label(title.c_str());
}

void Application::update_docx_menu() {
    if (!save_item_) return;
    if (docx_path_.empty()) save_item_->deactivate(); else save_item_->activate();
    menu_->redraw();
}

// Dialogs own only the user's decision; the engine already decided what is unsupported.
bool Application::confirm_omissions(const std::vector<DocxIssue>& issues, bool saving) {
    if (smoke_) return false;
    Fl_Text_Buffer buffer; // Declared before the dialog: the display must not outlive it.
    buffer.text(typelior::describe_issues(issues, DocxIssueKind::unsupported,[this](std::string_view id) { return presentation_.tr(id); }).c_str());
    using namespace typelior::property_ui;
    Dialog form(580, 400, saving ? "Save as DOCX" : "Open DOCX", presentation_);
    auto* message = new Fl_Box(20, 16, 540, 60);
    message->copy_label(presentation_.tr(saving
        ? "The document contains features DOCX export does not support yet. They are left out of the file. Continue?"
        : "This file uses features Typelior cannot represent yet. They are left out of the opened document. Continue?").c_str());
    message->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    auto* details = new Fl_Text_Display(20, 84, 540, 252);
    details->buffer(buffer);
    details->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    form.show(presentation_, dark_);
    return form.accepted();
}

// Undo restores the working document during this session, but say so beforehand.
bool Application::confirm_replace() {
    if (smoke_ || blank_document(*document_->snapshot())) return true;
    return fl_choice("%s", presentation_.tr("Cancel").c_str(), presentation_.tr("Open").c_str(), nullptr,
        presentation_.tr("Opening a file replaces the current document. Undo brings it back during this session. Continue?").c_str()) == 1;
}

// Automated smoke rethrows so a failure fails the test instead of waiting in an alert.
void Application::report_file_error(const char* headline, const std::exception& error) {
    if (smoke_) throw;
    fl_alert("%s\n\n%s", presentation_.tr(headline).c_str(), presentation_.tr(error.what()).c_str());
}

// Load by path: fonts are prepared from the imported snapshot before it replaces the
// document, so the first layout never meets a family without resources.
bool Application::load_docx(const std::filesystem::path& path, const typelior::AcceptOmissions& accept) {
    const auto issues = typelior::open_docx(*document_, path, accept, [this](const Snapshot& imported) {
#ifdef TYPELIOR_PAGED_PREVIEW
        typelior::font_catalog().ensure_document(imported);
        sync_font_resources();
#else
        (void)imported;
#endif
    });
    if (!issues) return false;
#ifdef TYPELIOR_PAGED_PREVIEW
    active_->editor().clear_typing_format();
    active_->editor().break_group();
#endif
    const auto omitted = unsupported_count(*issues);
    // Permission to inspect a partial import is not permission to overwrite its
    // richer original. Only complete imports retain the direct Save destination.
    docx_path_ = omitted ? std::filesystem::path{} : path;
    docx_saved_revision_ = omitted ? 0 : document_->snapshot()->revision;
    docx_note_ = utf8(path.filename()) + (omitted ? " (" + std::to_string(omitted) + " " + presentation_.tr("features left out") + ")" : "");
    if(omitted) docx_note_ += " | " + presentation_.tr("Save as DOCX");
    docx_directory_ = utf8(path.parent_path());
    remember_docx_directory();
    update_title();
    update_docx_menu();
    status();
#ifdef TYPELIOR_PAGED_PREVIEW
    active_->focus_editor();
#endif
    return true;
}

bool Application::store_docx(const std::filesystem::path& path, const typelior::AcceptOmissions& accept) {
    const auto issues = typelior::save_docx(*document_, path, accept);
    if (!issues) return false;
    docx_path_ = path;
    docx_saved_revision_ = document_->snapshot()->revision;
    const auto omitted = unsupported_count(*issues);
    docx_note_ = presentation_.tr("Saved") + ": " + utf8(path.filename()) +
        (omitted ? " (" + std::to_string(omitted) + " " + presentation_.tr("features left out") + ")" : "");
    docx_directory_ = utf8(path.parent_path());
    remember_docx_directory();
    update_title();
    update_docx_menu();
    status();
    return true;
}

// Only the folder is stored, never a file name, and not during automated smoke runs.
void Application::remember_docx_directory() {
    if (!preferences_) return;
    preferences_->set("docxDirectory", docx_directory_.c_str());
    preferences_->flush();
}

void Application::open_docx_dialog() {
    try {
        Fl_Native_File_Chooser chooser(Fl_Native_File_Chooser::BROWSE_FILE);
        chooser.title(presentation_.tr("Open DOCX").c_str());
        chooser.filter("Word documents\t*.docx\nAll files\t*");
        if (!docx_directory_.empty()) chooser.directory(docx_directory_.c_str());
        if (chooser.show() != 0) return;
        const auto path = utf8_path(chooser.filename());
        if (!confirm_replace()) return;
        load_docx(path, [this](const std::vector<DocxIssue>& issues) { return confirm_omissions(issues, false); });
    } catch (const std::exception& error) { report_file_error("The file could not be opened.", error); }
}

// Save re-exports to the known path; Save as always asks and keeps the old file untouched.
void Application::save_docx_file(bool choose_path) {
    try {
        auto path = docx_path_;
        if (choose_path || path.empty()) {
            Fl_Native_File_Chooser chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
            chooser.title(presentation_.tr("Save as DOCX").c_str());
            chooser.filter("Word documents\t*.docx");
            chooser.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM | Fl_Native_File_Chooser::USE_FILTER_EXT);
            if (!docx_directory_.empty()) chooser.directory(docx_directory_.c_str());
            const auto suggestion = docx_path_.empty() ? std::string("Document.docx") : utf8(docx_path_.filename());
            chooser.preset_file(suggestion.c_str());
            if (chooser.show() != 0) return;
            const auto chosen = utf8_path(chooser.filename());
            path = with_docx_extension(chosen);
            // The OS confirmed the name it returned; confirm the one with the added extension.
            if (path != chosen && std::filesystem::exists(path) && !smoke_ &&
                fl_choice("%s", presentation_.tr("Cancel").c_str(), presentation_.tr("Replace").c_str(), nullptr,
                          presentation_.tr("A file with this name already exists. Replace it?").c_str()) != 1) return;
        }
        store_docx(path, [this](const std::vector<DocxIssue>& issues) { return confirm_omissions(issues, true); });
    } catch (const std::exception& error) { report_file_error("The file could not be saved.", error); }
}
