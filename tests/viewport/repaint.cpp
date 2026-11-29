// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <turjan/render.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/fl_draw.H>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

using namespace fltk_writer;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

struct DamageWindow : Fl_Double_Window {
    using Fl_Double_Window::Fl_Double_Window;
    Fl_Widget* canvas = nullptr;
    bool recording = false;
    int largest_area = 0, paints = 0;
    // Record the real window paint clip, including any accidental full damage
    // propagated by a child. Tests compare the resulting pixels as well.
    void draw() override {
        if (recording) {
            int x, y, width, height;
            fl_clip_box(canvas->x(), canvas->y(), canvas->w(), canvas->h(), x, y, width, height);
            largest_area = std::max(largest_area, width * height);
            ++paints;
        }
        Fl_Double_Window::draw();
    }
    void record() { largest_area = 0; paints = 0; recording = true; }
};

// Wait for the real worker without running GUI timeouts: the test controls the
// exact pending/current publication boundary, independently of CPU scheduling.
void ready(LayoutSession& session) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!session.result() && session.error().empty() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    require(bool(session.result()), "Layout did not finish successfully");
}

// Capture real window pixels, excluding native scrollbar chrome. No clipboard,
// user document or default recovery directory participates in this scenario.
std::unique_ptr<Fl_RGB_Image> capture(DamageWindow& window) {
    auto* c = window.canvas;
    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window, c->x(), c->y(), c->w(), c->h()));
    require(bool(image) && image->d() == 3, "Cannot capture native canvas");
    return image;
}
bool equal(const Fl_RGB_Image& a, const Fl_RGB_Image& b) {
    if (a.data_w() != b.data_w() || a.data_h() != b.data_h() || a.d() != b.d()) return false;
    const int row_bytes = a.data_w() * a.d();
    const int stride_a = a.ld() ? a.ld() : row_bytes, stride_b = b.ld() ? b.ld() : row_bytes;
    for (int y = 0; y < a.data_h(); ++y)
        if (!std::equal(a.data()[0] + y * stride_a, a.data()[0] + y * stride_a + row_bytes, b.data()[0] + y * stride_b)) return false;
    return true;
}

// Partial repaint must have exactly the same final pixels as an explicit full
// repaint. This catches missed old ink, stale tiles and undersized dirty bounds.
void compare_full(DamageWindow& window) {
    Fl::flush();
    const auto partial = capture(window);
    window.canvas->redraw(); Fl::flush();
    const auto full = capture(window);
    require(equal(*partial, *full), "Partial repaint differs from complete current rendering");
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Supply explicit pinned font");
        std::ifstream file(argv[1], std::ios::binary);
        std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        auto document = std::make_shared<Document>();
        document->edit("Synthetic multipage document", [](Edit& edit) {
            edit.insert({1, 0}, "A short first line.");
            for (int i = 0; i < 110; ++i) edit.append_paragraph("Unchanged content must retain its raster and remain visible.");
        });
        auto session = std::make_shared<LayoutSession>(document, std::vector<FontBinding>{{"Liberation Serif", false, false, {FontFace(bytes)}}});
        ready(*session);
        DamageWindow window(940, 760, "Incremental repaint contracts");
        auto* view = new Fl_Paged_Writer_View(17, 13, 900, 720, session);
        window.end(); window.canvas = view->child(0);
        window.show(); view->refresh(); Fl::check();
        Fl::focus(nullptr); window.canvas->handle(FL_UNFOCUS); Fl::flush();
        const auto before = capture(window);
        const auto cached = view->cached_bytes();
        require(cached > 3 * 256 * 256 * 3, "Expected several visible cached tiles");

        view->insert_text("B");
        require(!view->layout() && !view->hit_at(250, 120), "Pending view accepted stale geometry");
        // Simulate a window exposure before publication, even if the worker has
        // already finished. The retained view result must still paint the page.
        window.canvas->redraw(); Fl::flush();
        require(equal(*before, *capture(window)), "Pending layout erased or changed retained page pixels");
        ready(*session); window.record(); view->refresh();
        require(view->cached_bytes() > 0 && view->cached_bytes() < cached, "Local edit discarded every tile or invalidated none");
        const auto retained_bytes = view->cached_bytes();
        Fl::flush();
        require(window.paints > 0 && window.largest_area < window.canvas->w() * window.canvas->h() / 4,
            "Single-line typing repainted the complete canvas");
        const auto typing_area = window.largest_area;
        compare_full(window);

        // An edit beyond the viewport must not request a canvas repaint.
        window.record();
        const auto last = document->snapshot()->paragraphs.back()->id;
        document->edit("Offscreen edit", [&](Edit& edit) { edit.insert({last, 0}, "Offscreen "); });
        ready(*session); view->refresh();
        require(window.canvas->damage() == 0, "Offscreen edit damaged visible canvas");
        Fl::flush(); require(window.paints == 0, "Offscreen edit repainted the window");

        // Wrapping, joins, history, font/page changes and changed page counts
        // exercise old/new ink removal as well as retained unchanged suffixes.
        for (int step = 0; step < 7; ++step) {
            if (step == 0) view->insert_text(std::string(300, 'W') + "e\xCC\x81\nSecond paragraph");
            if (step == 1) {
                view->scroll_to(0, 100000000); Fl::flush();
                view->select_all(); view->insert_text("Replacement\ne\xCC\x81\xCC\x81\xCC\x81");
            }
            if (step == 2) document->undo();
            if (step == 3) document->redo();
            if (step == 4) document->edit("Large glyphs", [](Edit& edit) {
                auto style = edit.state().paragraphs.front()->style; style.character.size = 960; edit.set_style(1, style);
            });
            if (step == 5) document->edit("Page dimensions", [](Edit& edit) {
                auto page = edit.state().page; page.width += 720; edit.set_page(page);
            });
            if (step == 6) document->undo();
            ready(*session); view->refresh(); compare_full(window);
        }
        // An unchanged poll and unchanged scroll are no-ops, not background
        // full redraws at the view's 30 ms timer frequency.
        window.record(); view->refresh(); view->scroll_to(view->scroll_x(), view->scroll_y()); Fl::flush();
        require(window.paints == 0, "Idle view scheduled a repaint");
        // Keep the caret visible before measuring a blink. A queued reveal after
        // the document shrank is an actual scroll and legitimately paints fully.
        view->select({{{1, 0}}, {{1, 0}}}); view->scroll_to(0, 0);
        view->focus_editor(); view->refresh(); Fl::flush();
        window.record();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!window.paints && std::chrono::steady_clock::now() < deadline) Fl::wait(.005);
        require(window.paints > 0 && window.largest_area < window.canvas->w() * window.canvas->h() / 20,
            "Caret blink repainted more than its local overlay");
        compare_full(window);
        view->select_all(); compare_full(window);
        view->select({{{1, 0}}, {{1, 0}}}); compare_full(window);
        window.hide();
        std::cout << "Typing damage " << typing_area << '/' << window.canvas->w() * window.canvas->h()
                  << " logical pixels; retained RGB " << retained_bytes << '/' << cached << " bytes\n";
        std::cout << "PASS retained pending page, partial typing clips, tile reuse, offscreen/idle no-op and exact repaint after reflow/history\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
