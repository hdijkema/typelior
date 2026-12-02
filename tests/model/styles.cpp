// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/formatting.h"
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool rejected = false; try { action(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Invalid style graph was accepted");
}
}
// Document definitions/usage inheritance, next style and exact history, without UI.
int main() {
    try {
        auto document = std::make_shared<Document>(); TextEditor editor(document), other(document);
        editor.insert("heading");
        StyleId base = 0, heading = 0;
        document->edit("Define and apply", [&](Edit& edit) {
            NamedStyle normal; normal.name = "Body"; normal.character.family = "Liberation Sans";
            normal.character.size = 260; normal.layout.space_after = 120;
            base = edit.add_named_style(normal);
            NamedStyle title; title.name = "Chapter"; title.based_on = base; title.next = base;
            title.character.bold = true; heading = edit.add_named_style(title);
            edit.apply_named_style(1, heading);
        });
        const auto initial = document->snapshot();
        require(find_paragraph(*initial, 1).style.character.family == "Liberation Sans" &&
            find_paragraph(*initial, 1).style.character.bold, "Style inheritance lost explicit/inherited font");
        document->edit("Update base", [&](Edit& edit) {
            auto value = find_named_style(edit.state(), base); value.character.size = 340; value.name = "Body text";
            edit.update_named_style(value);
        });
        require(find_paragraph(*document->snapshot(), 1).style.character.size == 340 &&
            find_paragraph(*initial, 1).style.character.size == 260, "Base update did not propagate immutably");
        document->undo(); require(find_paragraph(*document->snapshot(), 1).style == find_paragraph(*initial, 1).style, "Style update did not undo exactly");
        document->redo();
        const auto unchanged = document->snapshot();
        rejects([&] { document->edit("Cycle", [&](Edit& edit) { auto value = find_named_style(edit.state(), base); value.based_on = heading; edit.update_named_style(value); }); });
        rejects([&] { document->edit("Missing next", [&](Edit& edit) { auto value = find_named_style(edit.state(), base); value.next = 99999; edit.update_named_style(value); }); });
        rejects([&] { document->edit("Duplicate", [&](Edit& edit) { NamedStyle duplicate; duplicate.name = "Chapter"; edit.add_named_style(duplicate); }); });
        rejects([&] { document->edit("Referenced base", [&](Edit& edit) { edit.remove_named_style(base); }); });
        require(document->snapshot() == unchanged, "Rejected style command published partial changes");
        editor.select({{{1, 7}}, {{1, 7}}}); editor.insert("\nbody");
        const auto paragraph = editor.selection().last.position.paragraph;
        require(find_paragraph(*document->snapshot(), paragraph).style_definition == base &&
            !find_paragraph(*document->snapshot(), paragraph).style.character.bold && editor.insertion_style().size == 340,
            "Enter did not use next paragraph style/font");
        other.select({{{paragraph, 0}}, {{paragraph, 4}}});
        editor.select({{{paragraph, 1}}, {{paragraph, 3}}}); editor.format_characters({{}, {}, true, {}});
        const auto spans = find_paragraph(*document->snapshot(), paragraph).characters;
        document->edit("Rename style", [&](Edit& edit) { auto value = find_named_style(edit.state(), base); value.name = "Ordinary"; edit.update_named_style(value); });
        require(find_paragraph(*document->snapshot(), paragraph).style.name == "Ordinary" &&
            find_paragraph(*document->snapshot(), paragraph).characters == spans && other.selected_text() == "body", "Rename lost usage, direct spans or selection");
        document->edit("Style page break", [&](Edit& edit) { auto value = find_named_style(edit.state(), heading); value.layout.page_break_before = true; edit.update_named_style(value); });
        document->edit("Remove style break", [&](Edit& edit) { auto value = find_named_style(edit.state(), heading); value.layout.page_break_before = false; edit.update_named_style(value); });
        require(!find_paragraph(*document->snapshot(), 1).style.layout.page_break_before, "Removing inherited page break left a sticky boundary");
        document->edit("Explicit break", [&](Edit& edit) { auto value = find_paragraph(edit.state(), 1).style; value.layout.page_break_before = true; edit.set_style(1, value); });
        document->edit("Update heading", [&](Edit& edit) { auto value = find_named_style(edit.state(), heading); value.character.italic = true; edit.update_named_style(value); });
        require(find_paragraph(*document->snapshot(), 1).style.layout.page_break_before, "Definition update removed explicit paragraph boundary");
        document->edit("Remove leaf", [&](Edit& edit) { edit.remove_named_style(heading); });
        require(!find_paragraph(*document->snapshot(), 1).style_definition && find_paragraph(*document->snapshot(), 1).style.character.italic,
            "Deleting style did not detach usage preserving appearance");
        document->undo(); require(find_paragraph(*document->snapshot(), 1).style_definition == heading, "Style removal did not undo usage identity");
        Document recovered(document->checkpoint());
        require(recovered.snapshot()->styles == document->snapshot()->styles, "Checkpoint import changed style definitions");
        auto tables = std::make_shared<Document>(); TextEditor cell_editor(tables);
        StyleId cell_style = 0;
        tables->edit("Linked table origin", [&](Edit& edit) {
            NamedStyle value; value.name = "Cell origin"; value.character.size = 300;
            cell_style = edit.add_named_style(value); edit.apply_named_style(1, cell_style);
        });
        cell_editor.insert_table(1, 1); cell_editor.insert("cell"); cell_editor.insert_table_row(true);
        tables->edit("Update linked cells", [&](Edit& edit) { auto value = find_named_style(edit.state(), cell_style); value.character.size = 340; edit.update_named_style(value); });
        for (const auto& p : tables->snapshot()->paragraphs)
            require(p->style_definition == cell_style && p->style.character.size == 340, "New table/row cells lost the originating definition link");
        auto corrupt = std::make_shared<DocumentState>(*tables->snapshot());
        auto corrupt_paragraph = std::make_shared<Paragraph>(*corrupt->paragraphs.front());
        corrupt_paragraph->style.character.size = 420; corrupt->paragraphs.front() = corrupt_paragraph;
        rejects([&] { Document invalid({corrupt, tables->checkpoint().next_id}); });
        auto split = std::make_shared<Document>(); TextEditor split_editor(split);
        StyleId following = 0;
        split->edit("Styled split", [&](Edit& edit) {
            edit.insert({1, 0}, "abCD"); NamedStyle body; body.name = "Plain"; following = edit.add_named_style(body);
            NamedStyle heading; heading.name = "Head"; heading.next = following; heading.character.bold = true;
            const auto head = edit.add_named_style(heading); edit.apply_named_style(1, head);
            edit.format_characters(1, 2, 4, {{}, {}, {}, true});
        });
        split_editor.select({{{1, 2}}, {{1, 2}}}); split_editor.insert("\n");
        const auto& surviving = find_paragraph(*split->snapshot(), split_editor.selection().last.position.paragraph);
        require(surviving.style_definition == following && surviving.text == "CD" && character_style_at(surviving, 0).italic,
            "Next-style split lost surviving direct character formatting");
        // Navigation follows body/cell blocks, not allocation order. Nested cells
        // may be created after a later body paragraph was already allocated.
        Document navigation; ParagraphId last = 0, cell = 0, nested = 0;
        navigation.edit("Style navigation fixture",[&](Edit& edit) {
            last = edit.append_paragraph("Last body paragraph");
            const auto table = edit.insert_table(body_story,1,1,1);
            const auto story = find_table(edit.state(),table).cells.front();
            cell = find_story(edit.state(),story).blocks.front().id;
            const auto inner = edit.insert_table(story,1,1,1);
            nested = find_story(edit.state(),find_table(edit.state(),inner).cells.front()).blocks.front().id;
        });
        const auto before_navigation = navigation.snapshot();
        require(typelior::body_paragraphs(before_navigation) == std::vector<ParagraphId>{1,cell,nested,last} &&
                navigation.snapshot() == before_navigation,"Style usage navigation used registry order or changed authored state");
        rejects([&] { (void)typelior::body_paragraphs({}); });
        // Explicit off stays pinned even when it currently equals the base;
        // an absent effect follows a later base edit. Equality is not inheritance.
        Document inheritance; StyleId parent = 0, pinned = 0, inheriting = 0;
        inheritance.edit("Three-state fixture",[&](Edit& edit) {
            NamedStyle a; a.name = "Parent"; a.character.shadow = false; parent = edit.add_named_style(a);
            NamedStyle b; b.name = "Pinned"; b.based_on = parent; b.character.shadow = false; pinned = edit.add_named_style(b);
            NamedStyle c; c.name = "Inheriting"; c.based_on = parent; inheriting = edit.add_named_style(c);
        });
        inheritance.edit("Change base effect",[&](Edit& edit) {
            auto a = find_named_style(edit.state(),parent); a.character.shadow = true; edit.update_named_style(a);
        });
        require(!resolve_named_style(*inheritance.snapshot(),pinned).character.shadow &&
                 resolve_named_style(*inheritance.snapshot(),inheriting).character.shadow,"Explicit off and inherited effect were collapsed");
        std::cout << "PASS style definitions, inherited updates, rename/remove, next paragraph, cycles, direct formatting, nested navigation and history\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
