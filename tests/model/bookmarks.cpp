// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/fields.h>
#include <iostream>
#include <stdexcept>

using namespace fltk_writer;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

// Keep expected failures explicit and effective in Release builds.
template<class Exception, class Action>
void rejects(Action action) {
    try { action(); }
    catch (const Exception&) { return; }
    throw std::runtime_error("Expected rejection was absent");
}

// Cross references track text identity and restore across structural edits. Page
// data below is synthetic input to evaluation, not a claim of actual pagination.
void bookmarks_and_fields() {
    Document doc;
    BookmarkId chapter = 0;
    FieldId ref = 0, page_ref = 0, page = 0, count = 0;
    doc.edit("Chapter and references", [&](Edit& edit) {
        edit.insert({1, 0}, "Chapter one");
        const auto second = edit.append_paragraph("References");
        chapter = edit.add_bookmark("chapter", {{{1, 0}}, {{1, 7}, Affinity::before}});
        ref = edit.add_field(FieldKind::bookmark_text, {{second, 10}}, chapter);
        page_ref = edit.add_field(FieldKind::bookmark_page, {{second, 10}}, chapter);
        page = edit.add_field(FieldKind::page, {{second, 10}});
        count = edit.add_field(FieldKind::num_pages, {{second, 10}});
    });
    doc.clear_history();
    const auto original = doc.snapshot();
    require(evaluate_field(*original, ref).text == "Chapter", "REF did not resolve authored text");
    require(evaluate_field(*original, page).status == FieldStatus::needs_layout, "PAGE invented a number");
    require(evaluate_field(*original, page_ref).status == FieldStatus::needs_layout, "PAGEREF invented a number");
    require(evaluate_field(*original, count).status == FieldStatus::needs_layout, "NUMPAGES invented a total");
    require(original->paragraphs[1]->text == "References", "Field inserted generated/sentinel text");
    doc.edit("Prefix before bookmark", [](Edit& edit) { edit.insert({1, 0}, "X "); });
    require(evaluate_field(*doc.snapshot(), ref).text == "Chapter", "REF lost logical text after prefix");
    require(original->bookmarks[0].range.first.position.byte_offset == 0, "Old bookmark snapshot changed");
    ParagraphId trailing = 0;
    doc.edit("Split bookmark", [&](Edit& edit) { trailing = edit.split_paragraph({1, 5}); });
    require(doc.snapshot()->bookmarks[0].range.last.position.paragraph == trailing, "Split lost bookmark endpoint");
    require(evaluate_field(*doc.snapshot(), ref).text == "Cha\npter", "Cross-paragraph REF extraction wrong");
    doc.edit("Join bookmark", [&](Edit& edit) { edit.join_paragraphs(1, trailing); });
    require(evaluate_field(*doc.snapshot(), ref).text == "Chapter", "Join lost bookmark text");
    doc.edit("Delete bookmarked text", [](Edit& edit) { edit.erase(1, 2, 9); });
    require(evaluate_field(*doc.snapshot(), ref).text.empty(), "Deleted bookmark did not collapse");
    doc.undo();
    require(evaluate_field(*doc.snapshot(), ref).text == "Chapter", "Undo did not restore bookmarked text");
    const auto current = doc.snapshot();
    const auto history = doc.undo_label();
    FieldLayout layout{current->revision, 5, {2, 12}, {{chapter, {1, 7}}}};
    require(evaluate_field(*current, page, &layout).text == "12", "PAGE conflated displayed and physical number");
    require(evaluate_field(*current, count, &layout).text == "5", "NUMPAGES is not total physical pages");
    require(evaluate_field(*current, page_ref, &layout).text == "7", "PAGEREF used the occurrence page");
    require(doc.snapshot() == current && doc.undo_label() == history, "Evaluation dirtied document/history");
    layout.occurrence = {3, 0};
    require(evaluate_field(*current, page, &layout).text == "0", "Section display numbering cannot start at zero");
    auto invalid = layout;
    invalid.occurrence.physical_page = 6;
    rejects<std::invalid_argument>([&] { evaluate_field(*current, page, &invalid); });
    invalid = layout;
    invalid.bookmarks.push_back({chapter, {2, 9}});
    rejects<std::invalid_argument>([&] { evaluate_field(*current, page_ref, &invalid); });
    layout.bookmarks.clear();
    require(evaluate_field(*current, page_ref, &layout).status == FieldStatus::needs_layout, "Missing page map was invented");
    doc.edit("Change after layout", [](Edit& edit) { edit.insert({1, 0}, "new "); });
    rejects<RevisionConflict>([&] { evaluate_field(*doc.snapshot(), page, &layout); });
    doc.undo();
    rejects<RevisionConflict>([&] { evaluate_field(*doc.snapshot(), page, &layout); });
    doc.edit("Replace bookmark with same name", [&](Edit& edit) {
        edit.remove_bookmark(chapter);
        edit.add_bookmark("chapter", {{{1, 0}}, {{1, 1}}});
    });
    require(evaluate_field(*doc.snapshot(), ref).status == FieldStatus::missing_target, "REF rebound to a reused name");
    doc.undo();
    require(evaluate_field(*doc.snapshot(), ref).text == "Chapter", "Undo lost bookmark/reference identity");
    doc.redo();
    require(evaluate_field(*doc.snapshot(), page_ref).status == FieldStatus::missing_target, "Redo lost dangling-target status");
}

// Creation/removal shares text atomicity. Invalid/aborted object operations must
// neither publish partial metadata nor recycle IDs for future references.
void validation_and_atomicity() {
    Document doc;
    BookmarkId bookmark = 0;
    FieldId field = 0, aborted = 0;
    doc.edit("Seed", [&](Edit& edit) {
        edit.insert({1, 0}, "ab");
        bookmark = edit.add_bookmark("point", {{{1, 1}}, {{1, 1}}});
        field = edit.add_field(FieldKind::bookmark_text, {{1, 0}}, bookmark);
    });
    const auto before = doc.snapshot();
    rejects<std::invalid_argument>([&] {
        doc.edit("Duplicate", [&](Edit& edit) {
            edit.insert({1, 0}, "temporary");
            edit.add_bookmark("point", {{{1, 0}}, {{1, 0}}});
        });
    });
    require(doc.snapshot() == before, "Bad metadata published text or ranges");
    rejects<std::out_of_range>([&] {
        doc.edit("Unknown target", [&](Edit& edit) { edit.add_field(FieldKind::bookmark_page, {{1, 0}}, 999); });
    });
    rejects<std::invalid_argument>([&] {
        doc.edit("Page target", [&](Edit& edit) { edit.add_field(FieldKind::page, {{1, 0}}, bookmark); });
    });
    rejects<std::runtime_error>([&] {
        doc.edit("Abort", [&](Edit& edit) {
            aborted = edit.add_field(FieldKind::num_pages, {{1, 0}});
            throw std::runtime_error("abort");
        });
    });
    FieldId next = 0;
    doc.edit("Next", [&](Edit& edit) { next = edit.add_field(FieldKind::num_pages, {{1, 0}}); });
    require(next > aborted, "Aborted field ID was reused");
    doc.edit("Remove field", [&](Edit& edit) { edit.remove_field(field); });
    rejects<std::out_of_range>([&] { evaluate_field(*doc.snapshot(), field); });
    doc.undo();
    require(evaluate_field(*doc.snapshot(), field).status == FieldStatus::resolved, "Undo did not restore field");
    require(before->fields.size() == 1 && before->bookmarks.size() == 1, "Frozen metadata mutated");
}

// Reference extraction preserves UTF-8 and logical text even when the saved
// range points backwards across paragraphs; invalid byte endpoints reject atomically.
void unicode_and_reversed_ranges() {
    Document doc;
    FieldId ref = 0;
    doc.edit("Unicode range", [&](Edit& edit) {
        edit.insert({1, 0}, "caf\xC3\xA9");
        const auto second = edit.append_paragraph("tail");
        const auto bookmark = edit.add_bookmark("caf\xC3\xA9", {{{second, 4}}, {{1, 3}}});
        ref = edit.add_field(FieldKind::bookmark_text, {{1, 5}}, bookmark);
    });
    const auto before = doc.snapshot();
    require(evaluate_field(*before, ref).text == "\xC3\xA9\ntail", "Reversed Unicode range lost text");
    rejects<std::invalid_argument>([&] {
        doc.edit("Split UTF-8 endpoint", [](Edit& edit) {
            edit.add_bookmark("bad", {{{1, 4}}, {{1, 5}}});
        });
    });
    require(doc.snapshot() == before, "Invalid UTF-8 range published metadata");
    rejects<std::invalid_argument>([&] {
        doc.edit("Bad affinity", [](Edit& edit) {
            edit.add_field(FieldKind::page, {{1, 0}, static_cast<Affinity>(99)});
        });
    });
}

// This executable is standalone/headless as well as usable in Typelior's suite.
int main() {
    try {
        bookmarks_and_fields();
        validation_and_atomicity();
        unicode_and_reversed_ranges();
        std::cout << "PASS bookmarks, REF/PAGEREF/PAGE/NUMPAGES, revisioned evaluation and undo\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
