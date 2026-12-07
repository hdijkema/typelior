// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace fltk_writer;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

// Deliver the same FLTK event payload consumed by native dispatch. Restore the
// process-local event globals; clipboard 0 never replaces the user's OS clipboard.
void key(Fl_Paged_Writer_View& view, int code, std::string text = {}, int modifiers = 0) {
    const auto old_key = Fl::e_keysym, old_state = Fl::e_state, old_length = Fl::e_length;
    auto* old_text = Fl::e_text;
    Fl::e_keysym = code; Fl::e_state = modifiers;
    Fl::e_text = text.data(); Fl::e_length = static_cast<int>(text.size());
    const auto handled = view.child(0)->handle(FL_KEYDOWN);
    Fl::e_keysym = old_key; Fl::e_state = old_state; Fl::e_length = old_length; Fl::e_text = old_text;
    require(handled == 1, "Native edit key was not handled");
}
}

// Exercise native widget paths, not only the headless command API. The OS IME's
// candidate UI itself remains a separate manual platform qualification.
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Supply explicit font");
        std::ifstream file(argv[1], std::ios::binary);
        std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        auto document = std::make_shared<Document>();
        auto session = std::make_shared<LayoutSession>(document, std::vector<FontBinding>{{"Liberation Serif", false, false, {FontFace(bytes)}}});
        Fl_Double_Window first(650, 500, "Native input contracts");
        auto* left = new Fl_Paged_Writer_View(0, 0, 650, 500, session); first.end();
        Fl_Double_Window second(650, 500, "Shared second editing window");
        auto* right = new Fl_Paged_Writer_View(0, 0, 650, 500, session); second.end();
        first.show(); second.show(); left->focus_editor();
        key(*left, 'a', "a"); key(*left, 'b', "b"); key(*left, 'e', "\xC3\xA9", FL_CTRL | FL_ALT);
        require(document->snapshot()->paragraphs[0]->text == "ab\xC3\xA9", "Native UTF-8/AltGr input failed");
        key(*left, 'z', {}, FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text.empty(), "Native typing group undo failed");
        key(*right, 'y', {}, FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "ab\xC3\xA9", "Cross-window redo failed");
        key(*left, FL_BackSpace);
        require(document->snapshot()->paragraphs[0]->text == "ab", "Native backspace split UTF-8");
        key(*left, FL_Enter); key(*left, FL_Enter, {}, FL_SHIFT);
        Fl::copy("c\r\nd", 4, 0); left->paste(0);
        const auto state = document->snapshot();
        const auto& blocks = find_story(*state, body_story).blocks;
        require(blocks.size() == 3 && find_paragraph(*state, blocks[1].id).text == "\nc" &&
                find_paragraph(*state, blocks[2].id).text == "d", "Native Enter/Shift+Enter/paste broke structure");
        left->editor().select({{{1, 0}}, {{1, 2}}}); left->copy_selection(0);
        right->editor().select({{{1, 2}}, {{1, 2}}}); right->paste(0);
        require(document->snapshot()->paragraphs[0]->text == "abab", "Cross-window clipboard paste failed");
        right->editor().select({{{1, 0}}, {{1, 2}}}); right->cut_selection(0);
        require(document->snapshot()->paragraphs[0]->text == "ab", "Cut did not delete selection");
        key(*left, 'z', {}, FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "abab", "Undo from another window lost cut text");
        right->editable(false);
        const auto before = document->snapshot();
        key(*right, 'x', "x"); right->paste(0);
        require(document->snapshot() == before, "Read-only view accepted input");
        left->editor().select({{{1, 0}}, {{1, 0}}});
        key(*left, 'a', "a");
        Fl::compose_state = 1;
        key(*left, 'e', "\xC3\xA1");
        require(document->snapshot()->paragraphs[0]->text.starts_with("\xC3\xA1"), "FLTK composition replacement lost UTF-8 bytes");
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!session->result() && session->error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.005);
        left->refresh(); right->refresh();
        require(left->layout() && left->layout() == right->layout(), "Editing did not publish a shared current layout");
        left->select_all(); left->insert_text("caf\xC3\xA9  wereld");
        left->editor().select({{{1, 0}}, {{1, 0}}});
        const auto before_navigation = document->snapshot();
        key(*left, FL_Right, {}, FL_CTRL);
        require(left->selection().last.position.byte_offset == 7, "Native Ctrl+Right did not move by word");
        key(*left, FL_Right, {}, FL_CTRL | FL_SHIFT);
        require(left->editor().selected_text() == "wereld", "Native Ctrl+Shift+Right did not select a word");
        key(*left, FL_Left, {}, FL_CTRL); key(*left, FL_Left, {}, FL_CTRL);
        require(left->selection().last.position.byte_offset == 0 && document->snapshot() == before_navigation,
            "Native Ctrl+Left changed text or split UTF-8");
        Fl::compose_state = 1;
        key(*left, FL_Delete, "\x7F", FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "wereld" && Fl::compose_state == 0,
            "Ctrl+Delete did not erase a word/reset composition");
        right->editable(true); key(*right, 'z', {}, FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "caf\xC3\xA9  wereld" && left->selection().last.position.byte_offset == 0,
            "Cross-window word-delete undo lost original text/caret");
        key(*left, 'y', {}, FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "wereld", "Native word-delete redo failed");
        key(*left, 'z', {}, FL_CTRL); key(*left, FL_End, {}, FL_CTRL);
        key(*left, FL_BackSpace, "\x7F", FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "caf\xC3\xA9  ", "Ctrl+Backspace did not erase a complete word");
        key(*right, 'z', {}, FL_CTRL);
        require(left->selection().last.position.byte_offset == 13, "Backward word-delete undo lost original caret");
        right->editable(false);
        const auto read_only = document->snapshot();
        key(*right, FL_BackSpace, "\x7F", FL_CTRL); key(*right, FL_Delete, {}, FL_CTRL);
        require(document->snapshot() == read_only, "Read-only word delete changed the document");
        left->editor().select({{{1, 7}}, {{1, 13}}}); key(*left, FL_BackSpace, {}, FL_CTRL);
        require(document->snapshot()->paragraphs[0]->text == "caf\xC3\xA9  ", "Ctrl+Backspace extended an existing selection");
        key(*left, 'z', {}, FL_CTRL);
        require(left->editor().selected_text() == "wereld", "Word-delete undo lost the selected range");
        left->select_all(); left->insert_text("first\n\nlast");
        left->editor().select({{{1, 5}}, {{1, 5}}}); key(*left, FL_Delete, {}, FL_CTRL);
        require(document->snapshot()->paragraphs.size() == 2 && document->snapshot()->paragraphs[0]->text == "first",
            "Native word delete skipped an empty paragraph");
        key(*left, 'z', {}, FL_CTRL);
        require(document->snapshot()->paragraphs.size() == 3 && left->selection().last.position.byte_offset == 5,
            "Native paragraph-join undo did not restore topology/caret");
        const auto table_id = left->insert_table(2, 2);
        const auto table = find_table(*document->snapshot(), table_id);
        key(*left, 'a', "alpha"); key(*left, FL_Tab);
        key(*left, 'b', "beta"); key(*left, FL_Enter); key(*left, 's', "second");
        // This clipboard fixture deliberately selects only the current cell.
        // Native Ctrl+A now selects the main document and has its own regression.
        left->editor().select_all();
        require(left->editor().selected_text() == "beta\nsecond", "Cell typing/select-all escaped the cell");
        const auto third = find_story(*document->snapshot(), table.cells[2]).blocks.front().id;
        right->editable(true); right->editor().select({{{third, 0}}, {{third, 0}}});
        left->copy_selection(0); right->paste(0);
        require(right->editor().selection().last.position.paragraph != 1 && find_story(*document->snapshot(), table.cells[2]).blocks.size() == 2,
            "Cell paste did not preserve cell paragraphs");
        key(*left, FL_Tab, {}, FL_SHIFT);
        require(paragraph_story(*document->snapshot(), left->selection().last.position.paragraph) == table.cells[0], "Shift+Tab did not enter previous cell");
        const auto table_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!session->result() && session->error().empty() && std::chrono::steady_clock::now() < table_deadline) Fl::wait(.005);
        left->refresh(); right->refresh(); require(bool(left->layout()), "Table layout did not publish");
        key(*left, FL_Down);
        require(paragraph_story(*document->snapshot(), left->selection().last.position.paragraph) == table.cells[2], "Down arrow jumped sideways to the next column");
        left->remove_table(); key(*left, 'z', {}, FL_CTRL);
        require(!document->snapshot()->tables.empty() && paragraph_story(*document->snapshot(), left->selection().last.position.paragraph) == table.cells[2],
            "Native table removal undo lost the cell caret");
        const auto cell_caret = left->selection().last.position;
        left->insert_table_row(true);
        require(find_table(*document->snapshot(), table_id).rows == 3, "View row insertion did not delegate to canonical structure");
        key(*right, 'z', {}, FL_CTRL);
        require(left->selection().last.position.paragraph == cell_caret.paragraph, "Cross-window row undo lost editor caret");
        left->insert_table_column(false);
        require(find_table(*document->snapshot(), table_id).columns == 3, "View column insertion did not delegate to canonical structure");
        key(*right, 'z', {}, FL_CTRL);
        left->editable(false);
        const auto locked = document->snapshot();
        bool rejected_row = false, rejected_column = false;
        try { left->insert_table_row(true); } catch (const std::logic_error&) { rejected_row = true; }
        try { left->insert_table_column(true); } catch (const std::logic_error&) { rejected_column = true; }
        require(rejected_row && rejected_column && document->snapshot() == locked, "Read-only table growth changed state");
        left->editable(true);
        const auto nested_id = left->insert_table(1, 2); left->insert_text("inside");
        require(document->snapshot()->tables.size() == 2 && find_table(*document->snapshot(), nested_id).columns == 2,
            "View nested insertion did not retain parent topology");
        left->remove_table(); key(*right, 'z', {}, FL_CTRL);
        require(find_paragraph(*document->snapshot(), left->selected_paragraph()).text == "inside" && document->snapshot()->tables.size() == 2,
            "Cross-window nested removal undo lost inner text/caret");
        const auto typing_before = document->snapshot();
        const auto typing_at = left->selection().last.position;
        CharacterFormatPatch typing; typing.size=400; typing.scale_percent=95; typing.tracking=12;
        typing.baseline_raise=40; typing.kerning=KerningMode::threshold; typing.kerning_minimum=240;
        left->editor().format_characters(typing);
        require(document->snapshot() == typing_before && right->editor().character_format().size != 400 &&
                right->editor().character_format().tracking != 12,
            "Typing attributes changed authored state or another window");
        key(*left, 'q', "q");
        require(character_style_at(find_paragraph(*document->snapshot(), typing_at.paragraph), typing_at.byte_offset).size == 400,
            "Native input ignored caret typing attributes");
        const auto inserted=character_style_at(find_paragraph(*document->snapshot(),typing_at.paragraph),typing_at.byte_offset);
        require(inserted.scale_percent==95 && inserted.tracking==12 && inserted.baseline_raise==40 &&
                inserted.kerning==KerningMode::threshold && inserted.kerning_minimum==240,
                "Native input lost book typography across the widget adapter");
        key(*left, 'z', {}, FL_CTRL);
        require(find_paragraph(*document->snapshot(), typing_at.paragraph).characters == find_paragraph(*typing_before, typing_at.paragraph).characters &&
            left->editor().character_format().size != 400, "Native undo retained stale typing attributes or styled text");
        first.hide(); second.hide();
        std::cout << "PASS native UTF-8/composition adapter, keyboard, clipboard, paragraph breaks and cross-window undo\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
