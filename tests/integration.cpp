// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/view.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <iostream>
#include <stdexcept>

using namespace fltk_writer;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

// Exercise document behavior through public APIs as an actual FLTK host. These
// scenarios belong to Typelior; core atomicity/unit contracts remain in writer.
void workflow() {
    auto doc = std::make_shared<Document>();
    ParagraphId second = 0;
    doc->edit("Seed", [&](Edit& edit) {
        edit.insert({1, 0}, "First paragraph");
        second = edit.append_paragraph("Second paragraph");
    });
    doc->clear_history();
    Fl_Double_Window window(900, 320);
    auto* left = new Fl_Writer_View(10, 10, 430, 300, doc);
    auto* right = new Fl_Writer_View(460, 10, 430, 300, doc);
    window.end();
    right->select_paragraph(second);
    auto review = doc->track({{{second, 7}, Affinity::before}, {{second, 16}}});
    const auto frozen = doc->snapshot();
    window.show();
    Fl::check();
    doc->edit("Shared edit", [&](Edit& edit) {
        edit.insert({second, 0}, "New ");
        auto style = frozen->paragraphs[1]->style;
        style.character.bold = true;
        style.character_origin = StyleOrigin::direct;
        style.layout.tabs = {720, 1440};
        edit.set_style(second, style);
    });
    Fl::check();
    require(left->selected_paragraph() == 1 && right->selected_paragraph() == second,
            "View selection leaked between views");
    require(review.value().first.position.byte_offset == 11, "Review-like range lost logical text");
    require(frozen->paragraphs[1]->text == "Second paragraph", "Frozen background input changed");
    doc->undo();
    require(review.value().first.position.byte_offset == 7 && !doc->snapshot()->paragraphs[1]->style.character.bold,
            "Compound undo lost range/format");
    doc->redo();
    require(review.value().first.position.byte_offset == 11 && doc->snapshot()->paragraphs[1]->style.character.bold,
            "Compound redo lost range/format");
    ParagraphId trailing = 0;
    doc->edit("Split reviewed paragraph", [&](Edit& edit) { trailing = edit.split_paragraph({second, 4}); });
    require(review.value().first.position.paragraph == trailing, "Split lost anchor identity");
    doc->undo();
    require(review.value().first.position.paragraph == second, "Undo split lost review-like range");
    bool invoked = false;
    try {
        doc->edit(frozen->revision, "Stale AI proposal", [&](Edit&) { invoked = true; });
        throw std::runtime_error("Stale AI revision accepted");
    } catch (const RevisionConflict&) {}
    require(!invoked, "Stale AI action was invoked");
    // Destroy one consumer while its sibling continues receiving real commits.
    delete left;
    doc->edit("Remaining view", [](Edit& edit) { edit.insert({1, 0}, "Still open: "); });
    Fl::check();
    require(right->document() == doc && right->selected_paragraph() == second,
            "Remaining view lost shared document");
    window.hide();
}

// Turn workflow failures into a nonzero CTest result, also in Release builds.
int main() {
    try {
        workflow();
        std::cout << "PASS Typelior shared views/ranges/styles/history/stale proposals/lifetime\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
