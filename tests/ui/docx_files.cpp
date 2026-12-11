// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include "../../src/application.h"
#include "../docx/fixtures.h"
#include "native_events.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include <FL/Fl.H>
#include <FL/Fl_Menu_Item.H>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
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

    wait_layout();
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
    require(docx_path_ == file && save_item_->active(), "Ordinary Undo forgot the file association");
    execute(undo);
    wait_layout();
    require(flatten(*document_->snapshot(), body_story) == edited, "Undo of Open did not restore the working document");
    require(docx_path_.empty() && !save_item_->active(), "Undo of Open retained an unsafe Save destination");
    require(std::string_view(window_.label()).find("native.docx") == std::string_view::npos,
            "Undo of Open retained the wrong filename in the title");
    // Direct document commands also cover keyboard/widget Undo/Redo paths that
    // bypass Application::execute; the observer must enforce the same policy.
    document_->redo();
    wait_layout();
    const auto reopened=flatten(*document_->snapshot(),body_story);
    if(reopened!=original) throw std::runtime_error("Redo of Open lost the opened document; expected="+original+"; actual="+reopened+
        "; undo="+document_->undo_label()+"; redo="+document_->redo_label());
    require(docx_path_.empty() && !save_item_->active(), "Redo of Open silently reassociated a file");
    const auto copy = folder / "restored-copy.docx";
    require(store_docx(copy, accept) && docx_path_ == copy, "Save As did not associate the restored document");
    const auto immutable_file = typelior::read_docx_file(file);
    document_->undo();
    wait_layout();
    require(docx_path_.empty() && !save_item_->active(), "Direct Undo bypassed file safety after Save As");
    require(typelior::read_docx_file(file) == immutable_file, "Undo/Redo changed the original file");
    document_->redo();
    wait_layout();

    // A declined decision leaves everything as it was; a corrupt file is rejected cleanly.
    const auto garbage = folder / "garbage.docx";
    { std::ofstream(garbage, std::ios::binary) << "not a package"; }
    const auto before = document_->snapshot();
    bool rejected = false;
    try { load_docx(garbage, accept); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected && document_->snapshot() == before, "A corrupt DOCX changed the document");
    const auto partial=folder/"partial.docx";
    const auto partial_bytes=typelior_test::package("<w:p><w:pPr><w:kinsoku/></w:pPr><w:r><w:t>Synthetic limited-profile text</w:t></w:r></w:p>","Liberation Serif");
    { std::ofstream output(partial,std::ios::binary); output.write(reinterpret_cast<const char*>(partial_bytes.data()),static_cast<std::streamsize>(partial_bytes.size())); }
    require(!load_docx(partial,[](const auto&) { return false; }) && document_->snapshot()==before,"Declined partial Open changed source");
    require(load_docx(partial,accept),"Approved partial Open failed"); wait_layout();
    require(docx_path_.empty() && !save_item_->active(),"Partial Open retained an unsafe original Save destination");
    require(store_docx(folder/"partial-copy.docx",accept),"Partial import could not be saved to a new destination");
    require(typelior::read_docx_file(partial)==partial_bytes,"Partial import/Save As changed the richer original");
    document_->undo(); wait_layout();
    execute(undo);
    wait_layout();
    docx_path_.clear();
    docx_note_.clear();
    update_docx_menu();
    update_title();
    // Imported note selection must pass the application's ribbon/status adapter,
    // not only the standalone writer widget's local editing/navigation probes.
    Document note_fixture;
    note_fixture.edit("Native note formatting",[](Edit& edit) {
        edit.insert({1,0},"Main text");
        for(auto kind:{AnchoredKind::footnote,AnchoredKind::endnote}) {
            const auto note=edit.insert_note({1,0},kind);const auto owner=find_object(edit.state(),note).content;
            edit.insert({find_story(edit.state(),owner).blocks.front().id,0},"Note text");
        }
    });
    const auto note_file=folder/"notes.docx";const auto note_bytes=export_docx(note_fixture.snapshot()).bytes;
    {std::ofstream output(note_file,std::ios::binary);output.write(reinterpret_cast<const char*>(note_bytes.data()),static_cast<std::streamsize>(note_bytes.size()));}
    require(load_docx(note_file,accept),"Note fixture Open failed");wait_layout();
    const auto note_source=document_->snapshot();const auto main_text=flatten(*note_source,body_story);
    const auto main_paragraph=find_story(*note_source,body_story).blocks.front().id;
    const auto main_style=find_paragraph(*note_source,main_paragraph).style;
    for(const auto& note:note_source->objects) {
        const auto p=find_story(*note_source,note.content).blocks.front().id;
        active_->select({{{p,0}},{{p,0}}});active_->do_callback();
        require(format_targets()==std::vector<ParagraphId>{p} && format_values().count==1,"Ribbon cannot query an imported note caret");
        typelior_test::NativeEvents::key(*active_->child(0),'a',FL_CTRL);
        require(active_->editor().selected_text()=="Note text","Native Ctrl+A escaped the imported note");
        execute(bold);wait_layout();execute(align_center);wait_layout();
        require(character_style_at(find_paragraph(*document_->snapshot(),p),0).bold && find_paragraph(*document_->snapshot(),p).style.layout.alignment==Alignment::center,"Ribbon formatting did not reach note text");
        execute(undo);wait_layout();require(find_paragraph(*document_->snapshot(),p).style.layout.alignment==Alignment::left,"Note alignment Undo failed");
        execute(redo);wait_layout();
        active_->select({{{p,9}},{{p,9}}});active_->insert_text(" edited");wait_layout();active_->do_callback();
        typelior_test::NativeEvents::key(*active_->child(0),FL_Enter);wait_layout();active_->do_callback();
        require(paragraph_story(*document_->snapshot(),active_->selected_paragraph())==note.content && format_values().count==1,"Enter escaped note context or broke ribbon state");
        execute(undo);wait_layout();
        require(find_paragraph(*document_->snapshot(),p).text=="Note text edited","Note typing/Enter Undo lost text");
        require(flatten(*document_->snapshot(),body_story)==main_text && find_paragraph(*document_->snapshot(),main_paragraph).style==main_style,"Note editing changed main text/formatting");
    }
    const auto edited_notes=folder/"notes-edited.docx";
    require(store_docx(edited_notes,accept) && load_docx(edited_notes,accept),"Edited notes did not save/reopen");wait_layout();
    for(const auto& note:document_->snapshot()->objects) {
        const auto p=find_story(*document_->snapshot(),note.content).blocks.front().id;
        require(find_paragraph(*document_->snapshot(),p).text=="Note text edited" && find_paragraph(*document_->snapshot(),p).style.layout.alignment==Alignment::center && character_style_at(find_paragraph(*document_->snapshot(),p),0).bold,"Reopened note lost text or ribbon formatting");
        active_->select({{{p,0}},{{p,0}}});active_->do_callback();
    }
    // Exercise the real host adapter for the independent header story, including
    // inline-image ownership while typing, splitting and applying ribbon styles.
    Document header_fixture;
    header_fixture.edit("Native header fixture",[](Edit& edit) {
        edit.insert({1,0},"Unchanged main text");const auto header=edit.ensure_header(240);
        const auto p=find_story(edit.state(),header).blocks.front().id;edit.insert({p,0},"Header text");
        std::vector<std::uint8_t> pixels(16,255);pixels[0]=0;pixels[5]=0;
        FrameGeometry size;size.width=360;size.height=240;
        edit.insert_image({p,11},size,2,2,pixels);edit.insert_image({p,14},size,2,2,pixels);
    });
    const auto header_file=folder/"header.docx";const auto header_bytes=export_docx(header_fixture.snapshot()).bytes;
    {std::ofstream output(header_file,std::ios::binary);output.write(reinterpret_cast<const char*>(header_bytes.data()),static_cast<std::streamsize>(header_bytes.size()));}
    require(load_docx(header_file,accept),"Header fixture Open failed");wait_layout();
    const auto header_body=flatten(*document_->snapshot(),body_story);
    const auto header=document_->snapshot()->header;const auto hp=find_story(*document_->snapshot(),header).blocks.front().id;
    active_->select({{{hp,0}},{{hp,0}}});active_->do_callback();require(format_targets()==std::vector<ParagraphId>{hp},"Header ribbon query failed");
    typelior_test::NativeEvents::key(*active_->child(0),'a',FL_CTRL);
    require(active_->editor().selected_text()==std::string("Header text")+std::string(note_reference_character)+std::string(note_reference_character),"Header Ctrl+A escaped to body");
    execute(bold);wait_layout();execute(align_center);wait_layout();
    active_->select({{{hp,11}},{{hp,11}}});active_->insert_text(" edited");wait_layout();active_->do_callback();
    typelior_test::NativeEvents::key(*active_->child(0),FL_Enter);wait_layout();active_->do_callback();execute(undo);wait_layout();
    require(document_->snapshot()->objects.size()==2 && paragraph_story(*document_->snapshot(),active_->selected_paragraph())==header,"Header split/Undo lost image/context");
    require(flatten(*document_->snapshot(),body_story)==header_body,"Header editing changed body");
    const auto header_edited=folder/"header-edited.docx";
    require(store_docx(header_edited,accept) && load_docx(header_edited,accept),"Edited header did not save/reopen");wait_layout();
    const auto h=find_story(*document_->snapshot(),document_->snapshot()->header).blocks.front().id;
    require(find_paragraph(*document_->snapshot(),h).text.starts_with("Header text edited") && document_->snapshot()->objects.size()==2 && character_style_at(find_paragraph(*document_->snapshot(),h),0).bold && find_paragraph(*document_->snapshot(),h).style.layout.alignment==Alignment::center,"Header text/images/formatting changed after reopen");
    // The host ribbon adapter must accept owned text-frame stories too.
    Document frame_fixture;
    frame_fixture.edit("Native frame fixture",[](Edit& edit) {
        edit.insert({1,0},"Main frame fixture");const auto first=edit.ensure_header(240,true),p=find_story(edit.state(),first).blocks.front().id;
        const auto anchor=edit.add_bookmark("FrameAnchor",{{{p,0}},{{p,0}}});FrameGeometry box;box.relative_to_page=true;box.x=2000;box.y=1500;box.width=3000;box.height=1400;
        const auto object=edit.add_anchored_object(AnchoredKind::text_box,anchor,box);const auto text=find_story(edit.state(),find_object(edit.state(),object).content).blocks.front().id;edit.insert({text,0},"Owned frame text");
    });
    const auto frame_file=folder/"frame.docx";const auto frame_bytes=export_docx(frame_fixture.snapshot()).bytes;
    {std::ofstream output(frame_file,std::ios::binary);output.write(reinterpret_cast<const char*>(frame_bytes.data()),static_cast<std::streamsize>(frame_bytes.size()));}
    require(load_docx(frame_file,accept),"Frame fixture Open failed");wait_layout();
    const auto frame=std::find_if(document_->snapshot()->objects.begin(),document_->snapshot()->objects.end(),[](const auto& o) {return o.kind==AnchoredKind::text_box;});
    require(frame!=document_->snapshot()->objects.end(),"Imported frame disappeared");const auto fp=find_story(*document_->snapshot(),frame->content).blocks.front().id;
    active_->select({{{fp,0}},{{fp,0}}});active_->do_callback();require(format_targets()==std::vector<ParagraphId>{fp},"Frame ribbon query failed");
    typelior_test::NativeEvents::key(*active_->child(0),'a',FL_CTRL);require(active_->editor().selected_text()=="Owned frame text","Host frame Ctrl+A escaped its story");
    execute(bold);wait_layout();active_->insert_text("Edited frame");wait_layout();active_->do_callback();
    const auto frame_edited=folder/"frame-edited.docx";require(store_docx(frame_edited,accept) && load_docx(frame_edited,accept),"Edited frame failed Save/Open");wait_layout();
    const auto edited_frame=std::find_if(document_->snapshot()->objects.begin(),document_->snapshot()->objects.end(),[](const auto& o) {return o.kind==AnchoredKind::text_box;});
    const auto& edited_frame_text=find_paragraph(*document_->snapshot(),find_story(*document_->snapshot(),edited_frame->content).blocks.front().id);
    require(edited_frame_text.text=="Edited frame" && character_style_at(edited_frame_text,0).bold,"Frame text/ribbon formatting changed after reopen");
    // Footer formatting uses the same host ribbon adapter and ordinary file path.
    auto footer_checkpoint=document_->checkpoint();auto footer_state=std::make_shared<DocumentState>(*footer_checkpoint.state);
    const auto footer_owner=footer_checkpoint.next_id++,footer_paragraph=footer_checkpoint.next_id++;
    footer_state->stories.push_back({footer_owner,StoryKind::footer,footer_owner,{{BlockKind::paragraph,footer_paragraph}}});
    footer_state->paragraphs.push_back(std::make_shared<const Paragraph>(Paragraph{footer_paragraph,"Owned footer"}));
    SectionProperties footer_section;footer_section.page=footer_state->page;footer_section.footer=footer_section.first_footer=footer_owner;footer_section.different_first_page=footer_state->different_first_header;footer_state->final_section=footer_section;footer_checkpoint.state=footer_state;
    Document footer_fixture(footer_checkpoint);const auto footer_source=folder/"footer-source.docx";const auto footer_bytes=export_docx(footer_fixture.snapshot()).bytes;
    {std::ofstream output(footer_source,std::ios::binary);output.write(reinterpret_cast<const char*>(footer_bytes.data()),static_cast<std::streamsize>(footer_bytes.size()));}
    require(load_docx(footer_source,accept),"Footer source Open failed");wait_layout();
    const auto footer_loaded_paragraph=find_story(*document_->snapshot(),document_->snapshot()->final_section->footer).blocks.front().id;
    active_->select({{{footer_loaded_paragraph,0}},{{footer_loaded_paragraph,0}}});active_->do_callback();require(format_targets()==std::vector<ParagraphId>{footer_loaded_paragraph},"Footer ribbon query failed");
    typelior_test::NativeEvents::key(*active_->child(0),'a',FL_CTRL);require(active_->editor().selected_text()=="Owned footer","Host footer Ctrl+A escaped its story");
    execute(bold);wait_layout();active_->insert_text("Edited footer");wait_layout();
    const auto footer_file=folder/"footer-edited.docx";require(store_docx(footer_file,accept) && load_docx(footer_file,accept),"Footer Save/Open failed");wait_layout();
    const auto& footer_loaded=*document_->snapshot();const auto& footer_result=find_paragraph(footer_loaded,find_story(footer_loaded,footer_loaded.final_section->footer).blocks.front().id);
    require(footer_result.text=="Edited footer" && character_style_at(footer_result,0).bold,"Footer ribbon formatting changed after reopen");
    fs::remove_all(folder);
}
#ifdef TYPELIOR_TEST_CAPTURE
// Run just the real DOCX workflow, independently of unrelated interaction stages.
// The smoke constructor uses synthetic content, bundled fonts and no user settings.
int Application::docx_test() {
    try {
        typelior_test::NativeEvents input;
        window_.show();
        test_hyperlinks();
        test_content_controls();
        test_numbering();
        test_ligatures();
        document_->edit("Synthetic DOCX workflow", [](Edit& edit) {
            edit.insert({1, 0}, "Before the table");
            const auto table = edit.insert_table(body_story, 1, 2, 2);
            edit.set_table_column_widths(table, {2000, 3000});
            const auto cell = find_table(edit.state(), table).cells.front();
            edit.insert({find_story(edit.state(), cell).blocks.front().id, 0}, "Cell text");
            edit.append_paragraph("After the table");
        });
        test_docx_files();
        window_.hide();
        return 0;
    } catch (const std::exception& error) {
        window_.hide();
        std::cerr << "DOCX workflow: " << error.what() << '\n';
        return 1;
    }
}
#endif
#endif
