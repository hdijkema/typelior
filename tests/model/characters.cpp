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
        auto appearance = std::make_shared<Document>(); TextEditor decorated(appearance);
        decorated.insert("caf\xC3\xA9 Ab9");
        decorated.select({{{1,0}},{{1,5}}});
        CharacterFormatPatch paint; paint.underline = TextLine::double_line; paint.strike = TextLine::single;
        paint.color = 0xc00000; paint.highlight = 0xffff00; paint.script = ScriptPosition::superscript;
        decorated.format_characters(paint);
        require(decorated.character_format().color == std::uint32_t{0xc00000} && decorated.character_format().underline == TextLine::double_line,
            "Appearance query lost explicit properties");
        const auto painted = appearance->snapshot();
        auto invalid_paint = paint; invalid_paint.color = automatic_color+1;
        rejects([&] { decorated.format_characters(invalid_paint); });
        require(appearance->snapshot() == painted,"Invalid appearance published a revision");
        decorated.clear_character_formatting();
        require(find_paragraph(*appearance->snapshot(),1).characters.empty(),"Clear formatting retained direct appearance");
        require(appearance->undo() && appearance->snapshot()->paragraphs.front()->characters == painted->paragraphs.front()->characters,
            "Undo failed to restore complete appearance");
        decorated.select({{{1,0}},{{1,9}}});
        require(!decorated.character_format().underline && !decorated.character_format().color,"Mixed appearance was reported as uniform");
        auto case_doc = std::make_shared<Document>(); TextEditor case_editor(case_doc);
        case_editor.insert("\xC5\xBF\xC3\xA9" "clair"); // long s changes from two bytes to one.
        case_editor.select({{{1,0}},{{1,2}}}); case_editor.format_characters({{},{},true,{}});
        case_doc->edit("Case anchors",[&](Edit& edit) {
            const auto bookmark = edit.add_bookmark("inside",{{{1,5},Affinity::after},{{1,8},Affinity::before}});
            edit.add_field(FieldKind::bookmark_text,{{1,6}},bookmark);
        });
        auto tracked = case_doc->track({{{1,2},Affinity::before},{{1,4},Affinity::after}});
        case_editor.select({{{1,0}},{{1,9}}}); const auto before_case = case_doc->snapshot();
        case_editor.change_case(CaseChange::upper);
        const auto& converted = find_paragraph(*case_doc->snapshot(),1);
        require(converted.text == "S\xC3\x89" "CLAIR" && character_style_at(converted,0).bold && !character_style_at(converted,1).bold &&
            case_editor.selection().last.position.byte_offset == 8,"Case conversion lost styles or variable-width UTF-8 selection");
        const auto& bookmark = case_doc->snapshot()->bookmarks.front();
        require(bookmark.range.first.position.byte_offset == 4 && bookmark.range.last.position.byte_offset == 7 &&
            case_doc->snapshot()->fields.front().at.position.byte_offset == 5 && tracked.value().first.position.byte_offset == 1 &&
            tracked.value().last.position.byte_offset == 3,"Case conversion collapsed internal bookmark/field/live positions");
        auto late = case_doc->track({{{1,1},Affinity::before},{{1,3},Affinity::before}});
        require(case_doc->undo() && find_paragraph(*case_doc->snapshot(),1).text == before_case->paragraphs.front()->text &&
            late.value().first.position.byte_offset == 2 && late.value().last.position.byte_offset == 4 &&
            case_doc->snapshot()->fields.front().at.position.byte_offset == 6,"Case undo failed to invert newly tracked endpoints");
        require(case_doc->redo() && late.value().first.position.byte_offset == 1 && late.value().last.position.byte_offset == 3,
            "Case redo failed to preserve inverse-mapped endpoints");
        auto growing = std::make_shared<Document>(); TextEditor grow_case(growing);
        grow_case.insert("\xC8\xBA" "q"); // A with stroke lowercases to a three-byte scalar.
        auto growth_range = growing->track({{{1,2},Affinity::before},{{1,3},Affinity::before}});
        grow_case.select({{{1,0}},{{1,3}}}); grow_case.change_case(CaseChange::lower);
        require(find_paragraph(*growing->snapshot(),1).text == "\xE2\xB1\xA5" "q" &&
            growth_range.value().first.position.byte_offset == 3 && growth_range.value().last.position.byte_offset == 4,
            "Case growth failed to map boundary positions");
        auto late_growth = growing->track({{{1,3},Affinity::before},{{1,4},Affinity::before}});
        require(growing->undo() && late_growth.value().first.position.byte_offset == 2 && late_growth.value().last.position.byte_offset == 3,
            "Inverse case growth lost late boundary positions");

        auto effects_doc = std::make_shared<Document>(); TextEditor effects_editor(effects_doc);
        effects_editor.insert("effect normal"); effects_editor.select({{{1,0}},{{1,6}}});
        CharacterFormatPatch effects;
        effects.underline = TextLine::wave; effects.underline_color = 0x0070c0;
        effects.shadow = true; effects.outline = true; effects.emboss = false; effects.engrave = false;
        effects.small_caps = true; effects.all_caps = false; effects.hidden = true;
        effects_editor.format_characters(effects);
        const auto applied_effects = effects_doc->snapshot();
        const auto projected_effects = effects_editor.character_format();
        require(projected_effects.underline_color == std::uint32_t{0x0070c0} && projected_effects.shadow == true &&
            projected_effects.small_caps == true && projected_effects.hidden == true,"Effect query lost authored values");
        effects_editor.select({{{1,0}},{{1,13}}});
        require(!effects_editor.character_format().shadow && !effects_editor.character_format().underline_color,
            "Mixed effect selection was flattened");
        effects_editor.select({{{1,0}},{{1,6}}});
        CharacterFormatPatch conflict; conflict.all_caps = true;
        bool bad_effect = false; try { effects_editor.format_characters(conflict); } catch (const std::invalid_argument&) { bad_effect = true; }
        require(bad_effect && effects_doc->snapshot() == applied_effects,"Conflicting caps published a draft");
        conflict.small_caps = false; effects_editor.format_characters(conflict);
        require(effects_editor.character_format().all_caps == true && effects_editor.character_format().small_caps == false,
            "Explicit false did not override inherited small caps");
        require(effects_doc->undo() && character_style_at(find_paragraph(*effects_doc->snapshot(),1),0).small_caps,
            "Effect undo lost the original flag");
        const auto retained = character_style_at(find_paragraph(*effects_doc->snapshot(),1),0);
        require(apply_character_patch({},character_patch(retained)) == retained,"Full typing patch lost font effects");

        std::cout << "PASS word/letter formatting, mixed state, typing, Unicode, split/join, history and checkpoint import\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
