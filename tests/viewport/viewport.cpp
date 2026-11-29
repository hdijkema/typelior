// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <fltk_writer/render.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace fltk_writer;
namespace {
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }

// Exercise the real worker/event loop with a deadline instead of an arbitrary sleep.
void wait(LayoutSession& session) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!session.result() && session.error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.005);
    require(bool(session.result()), session.error().empty() ? "Layout deadline exceeded" : session.error().c_str());
}
}

// Native installed-package scenario: two actual windows, worker revision races,
// physical hit transforms, independent selection/zoom/scroll, bounded tiles and PDF.
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Supply pinned font and explicit artifact directory");
        std::ifstream input(argv[1], std::ios::binary);
        std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        FontFace font(bytes);
        auto document = std::make_shared<Document>();
        ParagraphId second = 0;
        document->edit("Seed", [&](Edit& edit) {
            edit.insert({1, 0}, "Typelior native page viewport");
            second = edit.append_paragraph("Select text, scroll and zoom each view independently.");
            for (int i = 0; i < 80; ++i)
                edit.append_paragraph("Alpha beta gamma delta epsilon zeta eta theta iota kappa lambda office Cafe\xCC\x81. A second sentence causes natural wrapping.");
        });
        auto session = std::make_shared<LayoutSession>(document, std::vector<FontBinding>{{"Liberation Serif", false, false, {font}}});
        wait(*session);
        require(session->result()->pages.size() >= 3, "Expected automatic page flow");
        std::stop_source stop;
        stop.request_stop();
        bool cancelled = false;
        try { (void)layout_document(document->snapshot(), {{"Liberation Serif", false, false, {font}}}, {}, stop.get_token()); }
        catch (const LayoutCancelled&) { cancelled = true; }
        require(cancelled, "Pre-cancelled layout did not reject");
        Fl_Double_Window window(1280, 760, "Typelior native page contracts");
        auto* left = new Fl_Paged_Writer_View(10, 10, 620, 740, session);
        auto* right = new Fl_Paged_Writer_View(650, 10, 620, 740, session);
        window.end();
        window.show();
        left->refresh(); right->refresh();
        left->zoom(.6); right->zoom(1.2);
        right->dark_workspace(true);
        right->select_paragraph(second);
        require(left->selected_paragraph() == 1 && right->selected_paragraph() == second, "Selections are shared between views");
        const auto canonical = session->result();
        left->zoom(.25); left->zoom(4); left->zoom(.6);
        require(session->result() == canonical && right->zoom() == 1.2, "Zoom relaid out document or changed another view");
        bool invalid_zoom = false;
        try { left->zoom(0); } catch (const std::invalid_argument&) { invalid_zoom = true; }
        require(invalid_zoom && left->zoom() == .6, "Invalid zoom changed view state");
        right->zoom(4); Fl::check();
        require(right->cached_bytes() > 0 && right->cached_bytes() <= 16 * 1024 * 1024, "400% zoom allocated an unbounded page raster");
        right->zoom(1.2);
        const auto& line = canonical->pages[0].lines[0];
        const auto rect = left->page_rectangle(0);
        const auto& caret = line.carets[3];
        const auto hit = left->hit_at(rect.x + caret.x * .6 * 96 / 1440., rect.y + (line.top + line.height / 2) * .6 * 96 / 1440.);
        require(hit && hit->at.paragraph == line.paragraph && hit->at.byte_offset == caret.byte_offset, "Screen inverse lost intended UTF-8 caret");
        require(!left->hit_at(rect.x + 5, rect.y + rect.height + 5), "Page gap resolved as text");
        right->scroll_to(500, 900);
        require(right->scroll_y() > 0 && left->scroll_y() == 0, "Scrolling changed another view");
        right->scroll_to(0, 0);
        left->select({{{1, 1}}, {{1, 5}}});
        document->edit("Shift selection", [](Edit& edit) { edit.insert({1, 0}, "New "); });
        require(!left->layout() && !left->hit_at(rect.x + 20, rect.y + 20), "Stale geometry accepted a hit");
        require(left->selection().first.position.byte_offset == 5, "Live selection did not follow shared edit");
        for (int i = 0; i < 15; ++i)
            document->edit("Rapid edit", [](Edit& edit) { edit.insert({1, 0}, "x"); });
        wait(*session); left->refresh(); right->refresh();
        require(left->layout() == right->layout() && left->layout()->document == document->snapshot(), "Obsolete worker result published");
        require(document->undo(), "Undo failed");
        wait(*session); left->refresh(); right->refresh();
        require(left->layout()->document == document->snapshot(), "Undo did not trigger fresh geometry");
        const auto old_selection = left->selection();
        document->edit("Erase selected paragraph text", [](Edit& edit) {
            edit.erase(1, 0, edit.state().paragraphs.front()->text.size());
        });
        wait(*session); left->refresh(); right->refresh();
        document->undo();
        wait(*session); left->refresh(); right->refresh();
        require(left->selection().first.position.byte_offset == old_selection.first.position.byte_offset &&
                left->selection().last.position.byte_offset == old_selection.last.position.byte_offset,
                "Layout refresh lost exact selection restoration through erase/undo");
        const auto original_page = document->snapshot()->page;
        document->edit("Page setup", [&](Edit& edit) { auto page = original_page; page.margin_left += 360; edit.set_page(page); });
        wait(*session); left->refresh(); right->refresh();
        require(left->layout()->pages[0].lines[0].left == original_page.margin_left + 360, "Page setup did not reach viewport");
        document->undo();
        wait(*session); left->refresh(); right->refresh();
        document->edit("Unsupported format", [](Edit& edit) {
            auto style = edit.state().paragraphs.front()->style;
            style.character.bold = true;
            edit.set_style(1, style);
        });
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (session->error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.005);
        require(!session->result() && !session->error().empty(), "Missing font style was silently substituted");
        document->undo();
        wait(*session); left->refresh(); right->refresh();
        left->select({{{1, 0}}, {{1, 0}}}); // Keep output comparison free of selection overlays.
        Fl::check();
        require(left->cached_bytes() > 0 && left->cached_bytes() <= 16 * 1024 * 1024, "Visible tile cache is absent/unbounded");
        for (int i = 0; i < 12; ++i) { left->scroll_to(0, i * 100.); Fl::check(); }
        require(left->cached_bytes() <= 16 * 1024 * 1024, "Scrolling exceeded tile memory bound");
        left->scroll_to(0, 0);
        Fl::check();
        const auto output = std::filesystem::path(argv[2]);
        std::filesystem::create_directories(output);
        PageRenderer renderer;
        renderer.write_pdf(*left->layout(), output / "viewport.pdf");
        std::unique_ptr<Fl_RGB_Image> screen(fl_capture_window(&window, 0, 0, window.w(), window.h()));
        require(screen && fl_write_png((output / "viewport.png").string().c_str(), screen.get()) == 0, "Cannot capture native page viewport");
        const auto visible = left->page_rectangle(0);
        std::ofstream manifest(output / "geometry.json");
        manifest << "{\"window\":[1280,760],\"page\":[" << visible.x << ',' << visible.y << ',' << visible.width << ',' << visible.height
                 << "],\"dpi\":57.6,\"pages\":" << left->layout()->pages.size() << ",\"lines\":" << left->layout()->pages[0].lines.size()
                 << ",\"first_page_lines\":[";
        bool comma = false;
        for (const auto& geometry : left->layout()->pages[0].lines) {
            if (comma) manifest << ',';
            comma = true;
            manifest << '[' << geometry.top / 20 << ',' << geometry.height / 20 << ']';
        }
        manifest << "]}\n";
        require(bool(manifest), "Cannot save viewport geometry");
        Fl_Double_Window other(500, 400, "Independent window lifetime");
        auto* third = new Fl_Paged_Writer_View(0, 0, 500, 400, session);
        other.end(); other.show(); third->refresh();
        delete right;
        document->edit("Survivor", [](Edit& edit) { edit.insert({1, 0}, "Survivor "); });
        wait(*session); left->refresh(); third->refresh();
        require(left->layout() == third->layout(), "Destroying another view broke remaining windows");
        other.hide(); window.hide();
        // A pending large job must be cooperatively cancelled/joined on destruction.
        auto transient = std::make_unique<LayoutSession>(document, std::vector<FontBinding>{{"Liberation Serif", false, false, {font}}});
        const auto begin = std::chrono::steady_clock::now();
        transient.reset();
        require(std::chrono::steady_clock::now() - begin < std::chrono::seconds(2), "Cancelled worker shutdown exceeded deadline");
        std::cout << "PASS paginated windows, cancellation/revisions, zoom/hits, tracked selection, scroll/cache and canonical PDF\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
