// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/fields.h>
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>

using namespace fltk_writer;
namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
template<class Exception, class Action>
void rejects(Action action) {
    try { action(); }
    catch (const Exception&) { return; }
    throw std::runtime_error("Expected rejection was not raised");
}
ParagraphId first_paragraph(const DocumentState& state, StoryId id) {
    for (const auto& b : find_story(state, id).blocks)
        if (b.kind == BlockKind::paragraph) return b.id;
    throw std::runtime_error("Missing initial story paragraph");
}

// Interleave registry allocations deliberately. Story/block order, not allocation
// order, must control joins and REF text; cross-story ranges are always rejected.
void ordering_and_ranges() {
    Document document;
    ParagraphId after = 0, last = 0, cell = 0, box_text = 0;
    ObjectId table = 0, box = 0;
    FieldId reference = 0, across_table = 0;
    document.edit("Structured document", [&](Edit& e) {
        e.insert({1, 0}, "Before");
        after = e.append_paragraph("After");
        table = e.insert_table(body_story, 1, 1, 2);
        cell = first_paragraph(e.state(), find_table(e.state(), table).cells[0]);
        e.insert({cell, 0}, "Cell");
        const auto anchor = e.add_bookmark("frame-anchor", {{{1, 2}}, {{1, 2}}});
        box = e.add_anchored_object(AnchoredKind::text_box, anchor);
        box_text = first_paragraph(e.state(), find_object(e.state(), box).content);
        e.insert({box_text, 0}, "Box must not leak into REF");
        last = e.append_paragraph("Last");
        const auto target = e.add_bookmark("body-reference", {{{after, 0}}, {{last, 4}}});
        reference = e.add_field(FieldKind::bookmark_text, {{1, 0}}, target);
        const auto spanning = e.add_bookmark("table-span", {{{1, 0}}, {{after, 5}}});
        across_table = e.add_field(FieldKind::bookmark_text, {{1, 0}}, spanning);
    });
    const auto frozen = document.snapshot();
    validate_structure(*frozen);
    require(find_story(*frozen, body_story).blocks[1] == Block{BlockKind::table, table}, "Table block order lost");
    require(evaluate_field(*frozen, reference).text == "After\nLast", "REF followed registry/secondary stories");
    rejects<std::invalid_argument>([&] { evaluate_field(*frozen, across_table); });
    rejects<std::invalid_argument>([&] { document.track({{{cell, 0}}, {{1, 0}}}); });
    rejects<std::invalid_argument>([&] {
        document.edit("Cross-story bookmark", [&](Edit& e) { e.add_bookmark("bad", {{{cell, 0}}, {{1, 0}}}); });
    });
    rejects<std::invalid_argument>([&] {
        document.edit("Join across table", [&](Edit& e) { e.join_paragraphs(1, after); });
    });
    rejects<std::invalid_argument>([&] {
        document.edit("Cross-story join", [&](Edit& e) { e.join_paragraphs(cell, box_text); });
    });
    require(document.snapshot() == frozen, "Rejected structural edit published state");
    auto tracked = document.track({{{cell, 1}}, {{cell, 4}}});
    document.edit("Split cell", [&](Edit& e) {
        const auto trailing = e.split_paragraph({cell, 1});
        require(paragraph_story(e.state(), trailing) == paragraph_story(e.state(), cell), "Split escaped cell story");
        e.join_paragraphs(cell, trailing);
    });
    require(tracked.value().last.position.byte_offset == 4, "Cell split/join detached range");
    document.edit("Join body allocation gap", [&](Edit& e) { e.join_paragraphs(after, last); });
    require(find_paragraph(*document.snapshot(), after).text == "AfterLast", "Join used registry adjacency");
    require(document.undo() && document.undo(), "Structured history missing");
    require(evaluate_field(*document.snapshot(), reference).text == "After\nLast", "Undo lost story-aware REF");
    validate_structure(*frozen);
}

// A real deletion removes owned content and metadata in one revision. Foreign
// references remain unresolved by stable ID, while live ranges restore exactly.
void deletion_and_history() {
    Document document;
    ObjectId table = 0, flow = 0, tail = 0, note = 0;
    ParagraphId cell = 0, text = 0;
    BookmarkId target = 0, attachment = 0;
    FieldId reference = 0, page = 0;
    document.edit("Table and nested objects", [&](Edit& e) {
        e.insert({1, 0}, "Body");
        table = e.insert_table(body_story, 1, 1, 1);
        cell = first_paragraph(e.state(), find_table(e.state(), table).cells.front());
        e.insert({cell, 0}, "Cell text");
        e.insert_table(paragraph_story(e.state(), cell), 1, 1, 1);
        attachment = e.add_bookmark("attachment", {{{cell, 2}}, {{cell, 2}}});
        target = e.add_bookmark("cell-selection", {{{cell, 0}}, {{cell, 4}}});
        reference = e.add_field(FieldKind::bookmark_text, {{1, 0}}, target);
        flow = e.add_anchored_object(AnchoredKind::text_box, attachment);
        const auto story = find_object(e.state(), flow).content;
        text = first_paragraph(e.state(), story);
        e.insert({text, 0}, "One flow, two frames");
        tail = e.link_text_box(flow, attachment, {});
        page = e.add_field(FieldKind::page, {{text, 0}});
        const auto note_anchor = e.add_bookmark("note-anchor", {{{text, 0}}, {{text, 0}}});
        note = e.add_anchored_object(AnchoredKind::footnote, note_anchor);
        e.insert({first_paragraph(e.state(), find_object(e.state(), note).content), 0}, "Nested footnote");
        e.add_anchored_object(AnchoredKind::image, attachment);
    });
    const auto original = document.snapshot();
    const auto content = find_object(*original, flow).content;
    require(find_object(*original, tail).content == content && original->stories.size() == 5, "Linked frames cloned text");
    auto selection = document.track({{{text, 3}}, {{text, 12}}});
    rejects<std::invalid_argument>([&] {
        document.edit("Remove used anchor", [&](Edit& e) { e.remove_bookmark(attachment); });
    });
    document.edit("Shift attachment", [&](Edit& e) { e.insert({cell, 0}, "New "); });
    require(document.snapshot()->bookmarks.front().range.first.position.byte_offset == 6, "Object attachment did not follow text");
    document.undo();
    document.edit("Remove table tree", [&](Edit& e) { e.remove_table(table); });
    const auto removed = document.snapshot();
    validate_structure(*removed);
    require(removed->paragraphs.size() == 1 && removed->stories.size() == 1 && removed->objects.empty(), "Owned tree leaked after deletion");
    require(removed->tables.empty() && removed->bookmarks.empty() && removed->fields.size() == 1, "Deleted metadata leaked");
    require(evaluate_field(*removed, reference).status == FieldStatus::missing_target, "External field rebound deleted target");
    require(selection.value().first.position.paragraph == 1, "Deleted-story live range is dangling");
    require(document.undo(), "Table deletion cannot undo");
    validate_structure(*document.snapshot());
    require(selection.value().first.position.paragraph == text && selection.value().last.position.byte_offset == 12,
            "Undo did not restore exact deleted-story selection");
    require(evaluate_field(*document.snapshot(), reference).text == "Cell", "Undo did not restore REF target");
    FieldLayout layout{document.snapshot()->revision, 3, {2, 2}, {}};
    require(evaluate_field(*document.snapshot(), page, &layout).text == "2", "Text-box PAGE lost occurrence");
    layout.occurrence = {3, 3};
    require(evaluate_field(*document.snapshot(), page, &layout).text == "3", "Linked-frame occurrence conflated");
    auto late = document.track({{{cell, 1}}, {{cell, 4}}});
    require(document.redo() && late.value().first.position.paragraph == 1, "Redo left a late range dangling");
    require(document.undo() && late.value().last.position.byte_offset == 4, "Undo did not restore late registered range");
    document.edit("Remove entire flow from tail", [&](Edit& e) { e.remove_anchored_object(tail); });
    require(document.snapshot()->objects.size() == 1, "Whole flow or nested note survived removal");
    require(find_object(*document.snapshot(), document.snapshot()->objects.front().id).kind == AnchoredKind::image,
            "Unrelated image was removed");
    require(document.undo(), "Flow removal cannot undo");
    validate_structure(*original);
}

// Reject malformed graphs and aborted structure without changing the published
// snapshot. Background readers repeatedly validate only immutable complete states.
void validation_and_publication() {
    Document document;
    ObjectId aborted = 0, kept = 0, frame = 0;
    const auto initial = document.snapshot();
    rejects<std::runtime_error>([&] {
        document.edit("Abort structure", [&](Edit& e) {
            aborted = e.insert_table(body_story, 0, 2, 2);
            throw std::runtime_error("cancel");
        });
    });
    require(document.snapshot() == initial && !document.can_undo(), "Aborted topology entered history");
    document.edit("Keep structure", [&](Edit& e) {
        kept = e.insert_table(body_story, 0, 1, 1);
        const auto anchor = e.add_bookmark("root", {{{1, 0}}, {{1, 0}}});
        frame = e.add_anchored_object(AnchoredKind::text_box, anchor);
        e.link_text_box(frame, anchor, {});
    });
    require(kept > aborted, "Aborted structural identity was reused");
    auto malformed = *document.snapshot();
    malformed.stories.front().blocks.push_back({BlockKind::paragraph, 1});
    rejects<std::invalid_argument>([&] { validate_structure(malformed); });
    malformed = *document.snapshot();
    malformed.objects.back().next_frame = frame;
    rejects<std::invalid_argument>([&] { validate_structure(malformed); });
    malformed = *document.snapshot();
    malformed.tables.front().columns = 2;
    rejects<std::invalid_argument>([&] { validate_structure(malformed); });
    malformed = *document.snapshot();
    const auto cell_story = malformed.tables.front().cells.front();
    std::erase_if(malformed.stories.front().blocks, [&](const auto& block) { return block.id == kept; });
    for (auto& story : malformed.stories)
        if (story.id == cell_story) story.blocks.push_back({BlockKind::table, kept});
    rejects<std::invalid_argument>([&] { validate_structure(malformed); });
    const auto before = document.snapshot();
    rejects<std::invalid_argument>([&] {
        document.edit("Frame inside own story", [&](Edit& e) {
            const auto p = first_paragraph(e.state(), find_object(e.state(), frame).content);
            const auto anchor = e.add_bookmark("bad-frame", {{{p, 0}}, {{p, 0}}});
            e.link_text_box(e.state().objects.back().id, anchor, {});
        });
    });
    require(document.snapshot() == before, "Invalid attachment was published");
    std::atomic<bool> stop = false, valid = true;
    std::thread worker([&] {
        while (!stop.load()) {
            try { validate_structure(*document.snapshot()); }
            catch (...) { valid = false; }
        }
    });
    try {
        for (int i = 0; i < 30; ++i) {
            document.edit("Publish topology", [](Edit& e) { e.insert_table(body_story, 0, 1, 2); });
            document.undo();
            document.redo();
            document.undo();
        }
    } catch (...) {
        stop = true;
        worker.join();
        throw;
    }
    stop = true;
    worker.join();
    require(valid, "Background reader saw incomplete topology");
}
}

int main() {
    try {
        ordering_and_ranges();
        deletion_and_history();
        validation_and_publication();
        std::cout << "PASS canonical stories/blocks, tables, linked frames, notes, REF, deletion/history and snapshot readers\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
