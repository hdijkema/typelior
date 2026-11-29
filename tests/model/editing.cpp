// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/text_editor.h>
#include <iostream>

using namespace fltk_writer;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool rejected = false;
    try { action(); } catch (const std::exception&) { rejected = true; }
    require(rejected, "Invalid command was accepted");
}
}

// Public headless commands exercise canonical topology/history and independent
// view ranges, not a duplicated editing buffer or private helper implementation.
int main() {
    try {
        auto document = std::make_shared<Document>();
        TextEditor left(document), right(document);
        left.insert("e", true); left.insert("\xCC\x81", true); left.insert("x", true);
        require(document->snapshot()->paragraphs.front()->text == "e\xCC\x81x", "UTF-8 typing failed");
        require(left.selection().last.position.byte_offset == 4 && right.selection().last.position.byte_offset == 4, "Live caret mapping failed");
        document->undo();
        require(document->snapshot()->paragraphs.front()->text.empty(), "Typing did not undo as one group");
        document->redo();
        require(left.selection().last.position.byte_offset == 4, "Grouped redo lost caret");
        left.erase_backward(); left.erase_backward();
        require(document->snapshot()->paragraphs.front()->text.empty(), "Backspace split a combining grapheme");
        document->undo();
        require(document->snapshot()->paragraphs.front()->text == "e\xCC\x81", "Undo did not restore complete grapheme");
        left.insert("\r\nsecond\rthird\n");
        const auto& blocks = find_story(*document->snapshot(), body_story).blocks;
        require(blocks.size() == 4 && document->snapshot()->paragraphs.back()->text.empty(), "Plain paste did not preserve final paragraph break");
        left.select_all();
        require(left.selected_text() == "e\xCC\x81\nsecond\nthird\n", "Multi-paragraph copy lost whitespace");
        left.insert("replacement");
        require(document->snapshot()->paragraphs.size() == 1 && document->snapshot()->paragraphs.front()->text == "replacement", "Range replacement did not join selected paragraphs");
        document->undo();
        require(document->snapshot()->paragraphs.size() == 4, "Undo lost paragraph identities");
        left.select({{{1, 0}}, {{1, 0}}});
        left.soft_break();
        require(document->snapshot()->paragraphs.front()->text.starts_with("\n") && document->snapshot()->paragraphs.size() == 4, "Soft break became a paragraph");
        rejects([&] { left.select({{{1, 2}}, {{1, 2}}}); });
        const auto before = document->snapshot();
        rejects([&] { left.insert(std::string("\xFF")); });
        require(document->snapshot() == before, "Failed insertion published content");
        auto compose_document = std::make_shared<Document>();
        TextEditor composing(compose_document), other(compose_document);
        composing.compose("a", 0); composing.compose("\xC3\xA1", 1);
        require(compose_document->snapshot()->paragraphs.front()->text == "\xC3\xA1", "Composition replacement used character counts instead of UTF-8 bytes");
        other.insert("outside");
        const auto concurrent = compose_document->snapshot();
        rejects([&] { composing.compose("b", 2); });
        require(compose_document->snapshot() == concurrent, "Stale composition deleted another view's text");
        DocumentCheckpoint checkpoint = document->checkpoint();
        auto restored = std::make_shared<Document>(checkpoint);
        require(restored->checkpoint().next_id == checkpoint.next_id && !restored->can_undo(), "Restore lost ID frontier or imported transient undo");
        restored->edit("Fresh identity", [&](Edit& edit) { require(edit.append_paragraph("new") >= checkpoint.next_id, "Restore reused an ID"); });
        checkpoint.next_id = 1;
        rejects([&] { Document invalid(checkpoint); });
        std::cout << "PASS typing groups, graphemes, replacements/breaks, compose conflicts and checkpoint identities\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
