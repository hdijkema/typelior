// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include <FL/Fl.H>
#include <FL/Fl_Menu_Item.H>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }

// Reading order, so identities and registry order do not influence the comparison.
std::string flatten(const DocumentState& state, StoryId story) {
    std::string text;
    for (const auto& block : find_story(state, story).blocks) {
        if (block.kind == BlockKind::paragraph) { text += find_paragraph(state, block.id).text + "|"; continue; }
        text += "[";
        for (const auto cell : find_table(state, block.id).cells) text += flatten(state, cell) + ";";
        text += "]";
    }
    return text;
}
}

// Real files and the live views: saving, opening over the working document and
// undoing must keep the shared layout, selection and typing path healthy.
void Application::test_docx_files() {
    namespace fs = std::filesystem;
    const auto folder = fs::temp_directory_path() / "typelior-docx-ui-test";
    fs::remove_all(folder);
    fs::create_directories(folder);
    const auto file = folder / "native.docx";
    const auto wait_layout = [&] {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!session_->result() && session_->error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.01);
        left_->refresh();
        require(session_->error().empty(), "Layout failed after a DOCX action");
        require(left_->layout() && left_->layout() == session_->result() && !left_->layout()->pages.empty(),
                "The view did not receive the layout of the opened document");
    };
    const auto accept = [](const std::vector<DocxIssue>&) { return true; };

    const auto original = flatten(*document_->snapshot(), body_story);
    require(!save_item_ || !save_item_->active(), "Save was active without a DOCX path");
    require(store_docx(file, accept) && fs::exists(file) && docx_path_ == file, "Save as DOCX failed");
    require(save_item_ && save_item_->active(), "Save stayed inactive after saving");
    require(std::string_view(window_.label()).find("native.docx") != std::string_view::npos &&
            std::string_view(window_.label()).find('*') == std::string_view::npos, "Title does not show the clean DOCX");

    // A working edit marks the title; opening then replaces everything as one undo step.
    active_->insert_text("Edited after save");
    status();
    require(std::string_view(window_.label()).find('*') != std::string_view::npos, "Title does not show unsaved changes");
    const auto edited = flatten(*document_->snapshot(), body_story);
    require(load_docx(file, accept), "Open DOCX failed");
    wait_layout();
    require(flatten(*document_->snapshot(), body_story) == original, "Opened content differs from the saved file");
    require(document_->undo_label() == "Open DOCX", "Open is not a single history step");
    require(std::string_view(window_.label()).find('*') == std::string_view::npos, "Title shows changes right after Open");

    // The views must accept input in the replaced document and share its layout.
    const auto selected = active_->selected_paragraph();
    require(selected && find_paragraph(*document_->snapshot(), selected).id == selected, "Selection points to a missing paragraph");
    active_->insert_text("typed after open");
    wait_layout();
    execute(undo);
    wait_layout();
    execute(undo);
    wait_layout();
    require(flatten(*document_->snapshot(), body_story) == edited, "Undo of Open did not restore the working document");
    execute(redo);
    wait_layout();
    require(flatten(*document_->snapshot(), body_story) == original, "Redo of Open lost the opened document");

    // A declined decision leaves everything as it was; a corrupt file is rejected cleanly.
    const auto garbage = folder / "garbage.docx";
    { std::ofstream(garbage, std::ios::binary) << "not a package"; }
    const auto before = document_->snapshot();
    bool rejected = false;
    try { load_docx(garbage, accept); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected && document_->snapshot() == before, "A corrupt DOCX changed the document");
    execute(undo);
    wait_layout();
    docx_path_.clear();
    docx_note_.clear();
    update_docx_menu();
    update_title();
    fs::remove_all(folder);
}
#endif
