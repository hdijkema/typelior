// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool failed = false; try { action(); } catch (const std::invalid_argument&) { failed = true; }
    require(failed, "Unsupported table command was accepted");
}
}

// Canonical table commands must remain independent of widgets/fonts/storage.
// All scenarios use synthetic text and public model/editor/checkpoint contracts.
int main() {
    try {
        auto document = std::make_shared<Document>();
        TextEditor editor(document), other(document);
        editor.insert("beforeafter");
        editor.select({{{1, 6}}, {{1, 6}}}); document->clear_history();
        const auto table_id = editor.insert_table(2, 2);
        const auto original = document->snapshot();
        const auto table = find_table(*original, table_id);
        const auto body = find_story(*original, body_story).blocks;
        require(body.size() == 3 && body[1] == Block{BlockKind::table, table_id} &&
            find_paragraph(*original, 1).text == "before" && find_paragraph(*original, body[2].id).text == "after", "Table insertion did not split the body at the caret");
        const auto first = find_story(*original, table.cells[0]).blocks[0].id;
        require(editor.selection().last.position.paragraph == first, "Insertion did not enter the first cell");
        require(document->undo() && document->snapshot()->tables.empty() && editor.selection().last.position.paragraph == 1 &&
            editor.selection().last.position.byte_offset == 6, "Table undo lost original caret/text");
        require(document->redo() && editor.selection().last.position.paragraph == first &&
            find_table(*document->snapshot(), table_id).cells == table.cells, "Table redo lost cell identities/caret");
        editor.move_cell(1); editor.move_cell(1);
        require(document->undo() && editor.selection().last.position.paragraph == 1 && editor.selection().last.position.byte_offset == 6,
            "A newly registered cell caret undid to body start instead of the insertion boundary");
        document->redo(); editor.select({{{first, 0}}, {{first, 0}}});
        editor.insert("caf\xC3\xA9\nsecond");
        require(find_story(*document->snapshot(), table.cells[0]).blocks.size() == 2, "Cell Enter did not create a cell paragraph");
        editor.select_all(); require(editor.selected_text() == "caf\xC3\xA9\nsecond", "Cell select-all escaped its story");
        const auto before = document->snapshot();
        rejects([&] { editor.insert_table(1, 1); });
        const auto second_cell = find_story(*before, table.cells[1]).blocks[0].id;
        rejects([&] { editor.select({{{first, 0}}, {{second_cell, 0}}}); });
        require(document->snapshot() == before, "Rejected cross-cell command changed the document");
        editor.insert("cell"); require(find_story(*document->snapshot(), table.cells[0]).blocks.size() == 1, "Cell replacement left extra paragraphs");
        require(editor.move_cell(1) && editor.selection().last.position.paragraph == second_cell, "Tab order is not row-major");
        editor.insert("other"); other.select({{{second_cell, 0}}, {{second_cell, 5}}});
        editor.move_cell(-1); editor.move_cell(-1);
        require(editor.selection().last.position.paragraph == 1 && editor.selection().last.position.byte_offset == 6, "First-cell Shift+Tab did not exit before table");
        const auto last = find_story(*document->snapshot(), table.cells.back()).blocks[0].id;
        editor.select({{{last, 0}}, {{last, 0}}}); editor.move_cell(1);
        require(editor.selection().last.position.paragraph == body[2].id, "Last-cell Tab did not exit after table");
        editor.select({{{second_cell, 2}}, {{second_cell, 2}}});
        editor.remove_table();
        require(document->snapshot()->tables.empty() && paragraph_story(*document->snapshot(), editor.selection().last.position.paragraph) == body_story,
            "Table removal did not map the caret to surviving text");
        require(document->undo() && editor.selection().last.position.paragraph == second_cell && editor.selection().last.position.byte_offset == 2 &&
            other.selected_text() == "other", "Table removal undo lost cell text/carets");
        auto restored = std::make_shared<Document>(document->checkpoint());
        TextEditor recovered(restored); recovered.select({{{second_cell, 5}}, {{second_cell, 5}}}); recovered.insert("!");
        require(find_paragraph(*restored->snapshot(), second_cell).text == "other!", "Restored cell was not editable");
        require(find_paragraph(*document->snapshot(), second_cell).text == "other", "Recovered editing mutated the original snapshot");
        editor.select({{{1, 0}}, {{1, 0}}});
        const auto unchanged = document->snapshot();
        rejects([&] { editor.insert_table(0, 1); }); rejects([&] { editor.insert_table(65, 1); });
        rejects([&] { editor.remove_table(); });
        require(document->snapshot() == unchanged, "Invalid table commands published changes");
        std::cout << "PASS table insertion/editing, story boundaries, Tab exits, checkpoint isolation and exact structural undo\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
