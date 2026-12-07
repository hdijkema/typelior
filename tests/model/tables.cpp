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
        // Mixed editor scope now uses two collapsed anchors. Individual tracked
        // ranges must still reject endpoints in different cells/stories.
        rejects([&] { (void)document->track({{{first, 0}}, {{second_cell, 0}}}); });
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
        // A separate authored table qualifies growth without coupling to UI/layout.
        auto bands = std::make_shared<Document>();
        TextEditor grow(bands), late(bands);
        const auto grown_id = grow.insert_table(2, 2);
        const auto old_cells = find_table(*bands->snapshot(), grown_id).cells;
        for (const auto* text : {"a", "b", "c", "d"}) { grow.insert(text); if (std::string_view(text) != "d") grow.move_cell(1); }
        const auto old_caret = grow.selection().last.position;
        bands->edit("Neighbor formatting", [&](Edit& edit) {
            auto style = find_paragraph(edit.state(), old_caret.paragraph).style;
            style.character.bold = true; style.layout.alignment = Alignment::center; style.layout.page_break_before = true;
            edit.set_style(old_caret.paragraph, style);
        });
        grow.insert_table_row(false);
        const auto added_row = find_table(*bands->snapshot(), grown_id);
        require(added_row.rows == 3 && added_row.columns == 2 && added_row.cells[0] == old_cells[0] &&
            added_row.cells[1] == old_cells[1] && added_row.cells[4] == old_cells[2] && added_row.cells[5] == old_cells[3],
            "Row insertion changed surviving cell identities/order");
        require(paragraph_story(*bands->snapshot(), grow.selection().last.position.paragraph) == added_row.cells[3], "Row insertion entered the wrong column");
        const auto inherited = find_paragraph(*bands->snapshot(), grow.selection().last.position.paragraph).style;
        require(inherited.character.bold && inherited.layout.alignment == Alignment::center && !inherited.layout.page_break_before,
            "Inserted cell did not inherit formatting without explicit page break");
        const auto inserted_first = find_story(*bands->snapshot(), added_row.cells[2]).blocks.front().id;
        late.select({{{inserted_first, 0}}, {{inserted_first, 0}}});
        bands->undo();
        require(grow.selection().last.position.paragraph == old_caret.paragraph && grow.selection().last.position.byte_offset == old_caret.byte_offset,
            "Row undo lost original caret");
        require(paragraph_story(*bands->snapshot(), late.selection().last.position.paragraph) == old_cells[2], "Late row caret undo lost neighbor fallback");
        bands->redo();
        grow.insert_table_column(false);
        const auto added_column = find_table(*bands->snapshot(), grown_id);
        require(added_column.columns == 3 && added_column.rows == 3 && added_column.cells[0] == old_cells[0] &&
            added_column.cells[2] == old_cells[1] && added_column.cells[6] == old_cells[2] && added_column.cells[8] == old_cells[3],
            "Column insertion changed surviving cell identities/order");
        grow.insert("new");
        Document cloned(bands->checkpoint());
        require(find_table(*cloned.snapshot(), grown_id).cells == added_column.cells &&
            find_paragraph(*cloned.snapshot(), grow.selection().last.position.paragraph).text == "new", "Grown table did not survive checkpoint import");
        const auto before_invalid = bands->snapshot();
        bool invalid_index = false;
        try { bands->edit("Invalid index", [&](Edit& edit) { edit.insert_table_row(grown_id, 100); }); }
        catch (const std::out_of_range&) { invalid_index = true; }
        require(invalid_index && bands->snapshot() == before_invalid, "Invalid row index changed state");
        Document bounded;
        ObjectId wide = 0;
        bounded.edit("Wide table", [&](Edit& edit) { wide = edit.insert_table(body_story, 1, 1, 64); });
        rejects([&] { bounded.edit("Excess column", [&](Edit& edit) { edit.insert_table_column(wide, 64); }); });
        auto nested = std::make_shared<Document>();
        TextEditor inside(nested);
        const auto outer_id = inside.insert_table(1, 1);
        inside.insert("outer text");
        const auto outer_paragraph = inside.selection().last.position.paragraph;
        inside.select({{{outer_paragraph, 5}}, {{outer_paragraph, 5}}});
        const auto inner_id = inside.insert_table(1, 2);
        const auto inner_cells = find_table(*nested->snapshot(), inner_id).cells;
        require(nested->snapshot()->tables.size() == 2 && nested->undo() && nested->snapshot()->tables.size() == 1 &&
            inside.selection().last.position.paragraph == outer_paragraph && inside.selection().last.position.byte_offset == 5,
            "Nested insertion undo escaped the parent cell");
        nested->redo(); inside.insert("inner");
        require(paragraph_story(*nested->snapshot(), inside.selection().last.position.paragraph) == inner_cells[0], "Nested typing escaped the inner cell");
        inside.insert_table_row(true);
        require(find_table(*nested->snapshot(), inner_id).rows == 2 && find_table(*nested->snapshot(), outer_id).rows == 1,
            "Nested row insertion modified the outer table");
        nested->undo();
        inside.move_cell(-1);
        require(inside.selection().last.position.paragraph == outer_paragraph && inside.selection().last.position.byte_offset == 5,
            "Nested first-cell Shift+Tab escaped the parent prefix");
        const auto inner_first = find_story(*nested->snapshot(), inner_cells[0]).blocks.front().id;
        inside.select({{{inner_first, 5}}, {{inner_first, 5}}});
        inside.move_cell(1); inside.move_cell(1);
        require(paragraph_story(*nested->snapshot(), inside.selection().last.position.paragraph) == find_table(*nested->snapshot(), outer_id).cells[0],
            "Nested last-cell Tab escaped the parent story");
        inside.select({{{inner_first, 5}}, {{inner_first, 5}}});
        inside.remove_table();
        require(nested->snapshot()->tables.size() == 1 && find_table(*nested->snapshot(), outer_id).cells.size() == 1,
            "Inner deletion removed the parent table");
        nested->undo();
        require(find_table(*nested->snapshot(), inner_id).cells == inner_cells, "Inner undo lost stable topology");
        auto deep = std::make_shared<Document>(); TextEditor depths(deep);
        for (int i = 0; i < 16; ++i) depths.insert_table(1, 1);
        const auto depth_limit = deep->snapshot();
        rejects([&] { depths.insert_table(1, 1); });
        require(deep->snapshot() == depth_limit, "Excessive nested insertion changed state");
        std::cout << "PASS table insertion/editing, story boundaries, Tab exits, checkpoint isolation and exact structural undo\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
