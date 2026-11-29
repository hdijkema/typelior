// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>

using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
void caret(TextEditor& editor, ParagraphId id, std::size_t byte) { editor.select({{{id, byte}}, {{id, byte}}}); }
bool at(const TextEditor& editor, ParagraphId id, std::size_t byte) {
    const auto range = editor.selection();
    return range.first.position.paragraph == id && range.last.position.paragraph == id &&
        range.first.position.byte_offset == byte && range.last.position.byte_offset == byte;
}
}

// Exercise public deletion/history contracts with synthetic memory only. Word
// movement may skip paragraphs; deletion must preserve unselected structural gaps.
int main() {
    try {
        auto document = std::make_shared<Document>();
        TextEditor editor(document), other(document);
        auto reset = [&](std::string_view text) {
            editor.select_all(); editor.insert(text); document->clear_history();
        };
        auto text = [&]() -> const std::string& { return document->snapshot()->paragraphs.front()->text; };
        const std::string accented = "caf\xC3\xA9  e\xCC\x81lan";
        reset(accented); caret(editor, 1, 0);
        editor.erase_word(1);
        require(text() == "e\xCC\x81lan" && at(editor, 1, 0), "Forward word delete split UTF-8 or lost the caret");
        require(document->undo() && text() == accented && at(editor, 1, 0), "Word undo did not restore original text/caret");
        require(document->redo() && text() == "e\xCC\x81lan", "Word redo failed");
        reset(accented); caret(editor, 1, accented.size());
        editor.erase_word(-1);
        require(text() == "caf\xC3\xA9  ", "Backward word delete split combining text");
        require(document->undo() && text() == accented && at(editor, 1, accented.size()), "Backward undo selected the deleted word instead of restoring the caret");

        reset("l\xE2\x80\x99homme\tfin"); caret(editor, 1, 0); editor.erase_word(1);
        require(text() == "fin", "Curly apostrophe or TAB broke word deletion");
        reset("42\xC2\xA0word"); caret(editor, 1, 0); editor.erase_word(1);
        require(text() == "word", "Word deletion did not consume NBSP");
        const std::string emoji = "a \xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7 b";
        reset(emoji); caret(editor, 1, 2); editor.erase_word(1);
        require(text() == "a b", "Word deletion split a ZWJ grapheme");
        require(document->undo() && text() == emoji && at(editor, 1, 2), "ZWJ deletion did not undo exactly");
        reset("een, twee"); caret(editor, 1, 0); editor.erase_word(1); editor.erase_word(1);
        require(text() == "twee", "Punctuation deletion failed");
        require(document->undo() && text() == ", twee", "Separate word deletions merged history");
        require(document->undo() && text() == "een, twee", "First word deletion did not undo");

        reset("one"); editor.soft_break(); editor.insert("two"); document->clear_history();
        caret(editor, 1, 3); editor.erase_word(1);
        require(text() == "onetwo" && document->snapshot()->paragraphs.size() == 1, "Soft break deletion changed paragraph topology");
        require(document->undo() && text() == "one\ntwo", "Soft break did not undo");
        reset("last\nnext"); caret(editor, 1, 0); editor.erase_word(1);
        require(text().empty() && document->snapshot()->paragraphs.size() == 2, "Deleting the final word also deleted the paragraph separator");

        reset("first\n\nsecond");
        const auto blocks = find_story(*document->snapshot(), body_story).blocks;
        document->edit("Second paragraph style", [&](Edit& edit) {
            auto style = find_paragraph(edit.state(), blocks[2].id).style;
            style.character.bold = true; edit.set_style(blocks[2].id, style);
        });
        document->clear_history(); caret(editor, 1, 5); editor.erase_word(1);
        require(text() == "first" && document->snapshot()->paragraphs.size() == 2 &&
            find_paragraph(*document->snapshot(), blocks[2].id).text == "second", "Boundary deletion ate an empty paragraph and following word");
        require(document->undo() && find_story(*document->snapshot(), body_story).blocks == blocks && at(editor, 1, 5), "Join undo lost original paragraph IDs/caret");
        caret(editor, blocks[2].id, 0); editor.erase_word(-1);
        require(document->snapshot()->paragraphs.size() == 2 && text() == "first" &&
            find_paragraph(*document->snapshot(), blocks[1].id).text == "second", "Backward boundary deletion skipped the empty paragraph");
        require(document->undo() && at(editor, blocks[2].id, 0) &&
            find_paragraph(*document->snapshot(), blocks[2].id).style.character.bold, "Join undo lost the restored paragraph's style/caret");
        reset("before\n  after");
        const auto indented = find_story(*document->snapshot(), body_story).blocks[1].id;
        caret(editor, indented, 2); editor.erase_word(-1);
        require(document->snapshot()->paragraphs.size() == 2 && text() == "before" &&
            find_paragraph(*document->snapshot(), indented).text == "after", "Deleting indentation crossed the paragraph boundary");

        reset("alpha\nbeta");
        const auto second = find_story(*document->snapshot(), body_story).blocks[1].id;
        editor.select({{{second, 2}}, {{1, 2}}}); editor.erase_word(1);
        require(text() == "alta" && document->snapshot()->paragraphs.size() == 1, "Word delete extended an existing reversed selection");
        require(document->undo() && editor.selected_text() == "pha\nbe" &&
            editor.selection().first.position.paragraph == second && editor.selection().last.position.paragraph == 1,
            "Selection undo lost direction or endpoints");

        reset("alpha beta");
        document->edit("Surviving reference", [](Edit& edit) { edit.add_bookmark("beta", {{{1, 6}}, {{1, 10}}}); });
        document->clear_history(); other.select({{{1, 6}}, {{1, 10}}}); caret(editor, 1, 0); editor.erase_word(1);
        require(text() == "beta" && other.selected_text() == "beta" &&
            document->snapshot()->bookmarks.front().range.first.position.byte_offset == 0, "Word deletion failed to transform another view/bookmark");
        require(document->undo() && other.selected_text() == "beta" &&
            document->snapshot()->bookmarks.front().range.first.position.byte_offset == 6, "Word undo did not restore reference positions");
        reset("");
        const auto empty = document->snapshot(); editor.erase_word(-1); editor.erase_word(1);
        require(document->snapshot() == empty && !document->can_undo(), "Document-edge no-op published history");
        editor.insert("a", true); const auto one = document->snapshot(); editor.erase_word(1);
        require(document->snapshot() == one, "End-of-document no-op published a revision");
        editor.insert("b", true);
        require(document->undo() && text() == "a", "No-op word delete failed to end the preceding typing group");
        bool rejected = false;
        const auto before_invalid = document->snapshot();
        try { editor.erase_word(0); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected && document->snapshot() == before_invalid, "Invalid word direction was accepted");

        reset("before");
        ParagraphId beyond = 0;
        document->edit("Table barrier", [&](Edit& edit) { edit.insert_table(body_story, 1, 1, 1); beyond = edit.append_paragraph("after"); });
        document->clear_history(); caret(editor, 1, 6);
        const auto barrier = document->snapshot(); editor.erase_word(1);
        caret(editor, beyond, 0); editor.erase_word(-1);
        require(document->snapshot() == barrier && !document->can_undo(), "Word deletion crossed a table or recorded a barrier no-op");
        std::cout << "PASS Unicode word deletion, paragraph barriers, selection/history/reference restoration and no-op boundaries\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
