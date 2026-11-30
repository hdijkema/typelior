// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool rejected = false;
    try { action(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Invalid character operation was accepted");
}
}

// Real command/history contracts; no widget, fonts, clipboard or persistent state.
int main() {
    try {
        auto document = std::make_shared<Document>();
        TextEditor editor(document), other(document);
        editor.insert("red green blue");
        editor.select({{{1, 4}}, {{1, 9}}}); other.select(editor.selection());
        const auto plain = document->snapshot();
        editor.format_characters({{}, {}, true, {}});
        const auto bold = document->snapshot();
        const auto& p = find_paragraph(*bold, 1);
        require(p.text == "red green blue" && p.characters.size() == 1 && p.characters[0].first == 4 && p.characters[0].last == 9 &&
            character_style_at(p, 4).bold && !character_style_at(p, 3).bold && !character_style_at(p, 9).bold,
            "Formatting changed neighboring text or missed the selected word");
        require(plain->paragraphs[0]->characters.empty() && other.selected_text() == "green", "Formatting changed another snapshot/selection");
        editor.select({{{1, 6}}, {{1, 7}}}); editor.format_characters({{}, {}, {}, true});
        editor.select({{{1, 4}}, {{1, 9}}});
        auto state = editor.character_format();
        require(state.bold == true && !state.italic && find_paragraph(*document->snapshot(), 1).characters.size() == 3,
            "Nested letter formatting or mixed state is wrong");
        document->undo();
        require(find_paragraph(*document->snapshot(), 1).characters == p.characters, "Character format did not undo exactly");
        editor.select({{{1, 9}}, {{1, 9}}});
        const auto before_typing = document->snapshot();
        editor.format_characters({{}, {}, {}, true});
        require(document->snapshot() == before_typing && editor.character_format().bold == true && editor.character_format().italic == true,
            "Caret formatting changed authored text or lost inherited bold");
        editor.insert("!", true);
        require(character_style_at(find_paragraph(*document->snapshot(), 1), 9).italic &&
            !character_style_at(find_paragraph(*document->snapshot(), 1), 10).italic, "Typing attributes leaked to following text");
        editor.select({{{1, 0}}, {{1, 0}}}); editor.insert("X");
        require(!character_style_at(find_paragraph(*document->snapshot(), 1), 0).bold && !editor.character_format().italic.value(),
            "Selection movement retained obsolete typing attributes");
        const auto original = document->snapshot();
        ParagraphId second = 0;
        document->edit("Split", [&](Edit& edit) { second = edit.split_paragraph({1, 7}); });
        document->edit("Join", [&](Edit& edit) { edit.join_paragraphs(1, second); });
        require(find_paragraph(*document->snapshot(), 1).characters == find_paragraph(*original, 1).characters &&
            find_paragraph(*document->snapshot(), 1).text == find_paragraph(*original, 1).text, "Split/join lost resolved character formatting");
        const auto unchanged = document->snapshot();
        rejects([&] { document->edit("Invalid", [&](Edit& edit) { edit.format_characters(1, 0, 2, {std::string{}, {}, {}, {}}); }); });
        require(document->snapshot() == unchanged, "Invalid patch published partial formatting");
        Document recovered(document->checkpoint());
        require(find_paragraph(*recovered.snapshot(), 1).characters == find_paragraph(*unchanged, 1).characters, "Checkpoint import lost spans");
        auto unicode = std::make_shared<Document>(); TextEditor unicode_editor(unicode);
        unicode_editor.insert("e\xCC\x81\xE7\x8C\xAB");
        rejects([&] { unicode_editor.select({{{1, 1}}, {{1, 3}}}); });
        rejects([&] { unicode->edit("UTF-8 split", [&](Edit& edit) { edit.format_characters(1, 2, 3, {{}, {}, true, {}}); }); });
        unicode_editor.select({{{1, 0}}, {{1, 3}}}); unicode_editor.format_characters({{}, 400, true, {}});
        unicode_editor.select({{{1, 3}}, {{1, 3}}}); unicode_editor.insert("\nnext");
        require(character_style_at(find_paragraph(*unicode->snapshot(), unicode_editor.selection().last.position.paragraph), 0).bold,
            "Paragraph splitting lost inherited typing style");
        for (const auto& paragraph : unicode->snapshot()->paragraphs) validate_character_spans(*paragraph);
        auto joined = std::make_shared<Document>();
        ParagraphId tail = 0;
        joined->edit("Different paragraph defaults", [&](Edit& edit) {
            edit.insert({1, 0}, "left"); tail = edit.append_paragraph("right");
            ParagraphStyle style; style.character = {"Liberation Mono", 360, false, true}; edit.set_style(tail, style);
            edit.join_paragraphs(1, tail);
        });
        require(character_style_at(find_paragraph(*joined->snapshot(), 1), 4).family == "Liberation Mono" &&
            character_style_at(find_paragraph(*joined->snapshot(), 1), 0).family == "Liberation Serif", "Join discarded right paragraph's default font");
        joined->edit("Remove styled middle", [&](Edit& edit) { edit.erase(1, 5, 8); });
        require(find_paragraph(*joined->snapshot(), 1).text == "leftrt" && character_style_at(find_paragraph(*joined->snapshot(), 1), 5).italic,
            "Deletion lost styled suffix or shifted its boundary incorrectly");
        joined->edit("Remove all direct characters", [&](Edit& edit) { edit.erase(1, 4, 6); });
        require(find_paragraph(*joined->snapshot(), 1).characters.empty(), "Deleting all styled text left stale spans");
        auto cells = std::make_shared<Document>(); TextEditor cell_editor(cells);
        cell_editor.insert("body"); cell_editor.insert_table(1, 1); cell_editor.insert("cell");
        const auto cell = cell_editor.selection().last.position.paragraph;
        cell_editor.select({{{cell, 1}}, {{cell, 3}}}); cell_editor.format_characters({{}, {}, true, {}});
        require(character_style_at(find_paragraph(*cells->snapshot(), cell), 1).bold &&
            !character_style_at(find_paragraph(*cells->snapshot(), cell), 0).bold && find_paragraph(*cells->snapshot(), 1).characters.empty(),
            "Cell character formatting escaped its selected text/story");
        auto invalid_state = std::make_shared<DocumentState>(*cells->snapshot());
        auto invalid_paragraph = std::make_shared<Paragraph>(*invalid_state->paragraphs.back());
        invalid_paragraph->characters = {{0, 100000, {"Liberation Serif", 220, true, false}}};
        invalid_state->paragraphs.back() = invalid_paragraph;
        rejects([&] { Document invalid({invalid_state, cells->checkpoint().next_id}); });
        std::cout << "PASS word/letter formatting, mixed state, typing, Unicode, split/join, history and checkpoint import\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
