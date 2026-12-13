// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <turjan/render.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
#include <source_location>

using namespace fltk_writer;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

struct DamageWindow : Fl_Double_Window {
    using Fl_Double_Window::Fl_Double_Window;
    Fl_Widget* canvas = nullptr;
    bool recording = false;
    std::string capture_prefix;
    int largest_area = 0, paints = 0;
    int local_largest_area = 0, local_paints = 0;
    // Record the real window paint clip, including any accidental full damage
    // propagated by a child. Tests compare the resulting pixels as well.
    void draw() override {
        if (recording) {
            int x, y, width, height;
            fl_clip_box(canvas->x(), canvas->y(), canvas->w(), canvas->h(), x, y, width, height);
            largest_area = std::max(largest_area, width * height);
            ++paints;
            // OS exposure/activation can request a whole-window repaint while
            // waiting for a timer. Measure an actual child-driven blink separately.
            if (!(damage() & FL_DAMAGE_ALL)) {
                local_largest_area = std::max(local_largest_area, width * height);
                ++local_paints;
            }
        }
        Fl_Double_Window::draw();
    }
    void record() { largest_area = 0; paints = 0; local_largest_area = 0; local_paints = 0; recording = true; }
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
void compare_full(DamageWindow& window, std::source_location at = std::source_location::current()) {
    Fl::flush();
    const auto partial = capture(window);
    auto& view=*static_cast<Fl_Paged_Writer_View*>(window.canvas->parent());
    const auto zoom=view.zoom(),sx=view.scroll_x(),sy=view.scroll_y();
    view.zoom(zoom+.001);view.zoom(zoom);view.scroll_to(sx,sy);
    window.canvas->redraw(); Fl::flush();
    const auto full = capture(window);
    if (!equal(*partial,*full)) {
        fl_write_png((window.capture_prefix+"-partial.png").c_str(),partial.get());
        fl_write_png((window.capture_prefix+"-full.png").c_str(),full.get());
        throw std::runtime_error("Partial repaint differs from complete rendering at test line "+std::to_string(at.line()));
    }
}

// Inspect actual themed selection pixels, not only equality with the same full
// paint implementation. Solid selection paper and contrasting ink must both exist.
void check_selection(Fl_Paged_Writer_View& view, DamageWindow& window, const std::string& capture_path) {
    const auto boxes = selection_boxes(*view.layout(), view.selection());
    require(!boxes.empty(), "Expected selected glyph geometry");
    const auto& box = boxes.front();
    const auto page = view.page_rectangle(box.page);
    const auto image = capture(window);
    const double density = double(image->data_w()) / window.canvas->w();
    const double scale = view.zoom() * 96 / 1440.;
    const int left = std::max(0, static_cast<int>(std::ceil((page.x + box.x * scale - window.canvas->x()) * density)) + 1);
    const int top = std::max(0, static_cast<int>(std::ceil((page.y + box.y * scale - window.canvas->y()) * density)) + 1);
    const int right = std::min(image->data_w(), static_cast<int>(std::floor((page.x + (box.x + box.width) * scale - window.canvas->x()) * density)) - 1);
    const int bottom = std::min(image->data_h(), static_cast<int>(std::floor((page.y + (box.y + box.height) * scale - window.canvas->y()) * density)) - 1);
    const int stride = image->ld() ? image->ld() : image->data_w() * 3;
    unsigned char br, bg, bb, fr, fg, fb;
    Fl::get_color(view.selection_color(), br, bg, bb);
    Fl::get_color(fl_contrast(FL_WHITE, view.selection_color()), fr, fg, fb);
    int background = 0, foreground = 0;
    for (int y = top; y < bottom; ++y) for (int x = left; x < right; ++x) {
        const auto* pixel = reinterpret_cast<const unsigned char*>(image->data()[0]) + y * stride + x * 3;
        if (pixel[0] == br && pixel[1] == bg && pixel[2] == bb) ++background;
        if (pixel[0] == fr && pixel[1] == fg && pixel[2] == fb) ++foreground;
    }
    require(background > 100 && foreground > 5, "Selection does not contain themed background and contrasting glyphs");
    require(fl_write_png(capture_path.c_str(), image.get()) == 0, "Cannot save selection capture");
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "Supply explicit pinned font and capture path prefix");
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
        window.capture_prefix = argv[2];
        auto* view = new Fl_Paged_Writer_View(17, 13, 900, 720, session);
        view->selection_color(fl_rgb_color(0, 102, 204));
        window.end(); window.canvas = view->child(0);
        window.show(); view->refresh(); Fl::check();
        Fl::focus(nullptr); window.canvas->handle(FL_UNFOCUS); Fl::flush();
        const auto before = capture(window);
        const auto cached = view->cached_bytes();
        require(cached > 3 * 256 * 256 * 3, "Expected several visible cached tiles");

        document->edit("General callback retains pending contract",[](Edit& edit) {edit.insert({1,0},"B");});
        require(!view->layout() && !view->hit_at(250, 120), "Pending view accepted stale geometry");
        // Simulate a window exposure before publication, even if the worker has
        // already finished. The retained view result must still paint the page.
        window.canvas->redraw(); Fl::flush();
        require(equal(*before, *capture(window)), "Pending layout erased or changed retained page pixels");
        ready(*session); window.record(); view->refresh();
        require(view->cached_bytes() == cached, "Local edit discarded retained tiles instead of repairing strips");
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
        for (int step = 0; step < 8; ++step) {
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
            if (step == 7) document->edit("Mixed character sizes", [](Edit& edit) {
                edit.format_characters(1, 0, 3, {{}, 480, {}, {}});
            });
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
        while (!window.local_paints && std::chrono::steady_clock::now() < deadline) Fl::wait(.005);
        require(window.local_paints > 0 && window.local_largest_area < window.canvas->w() * window.canvas->h() / 20,
            "Caret blink repainted more than its local overlay");
        compare_full(window);
        // A paint-only edit can retain every glyph metric. Its cached pixels
        // must still change, and removing the effect must clear old ink/fill.
        auto paint = [&](const CharacterFormatPatch& patch) {
            view->editor().select({{{1,0}},{{1,3}}}); view->editor().format_characters(patch);
            view->editor().select({{{1,3}},{{1,3}}});
            ready(*session); view->refresh(); view->scroll_to(0,0);
            Fl::focus(nullptr); window.canvas->handle(FL_UNFOCUS); compare_full(window);
        };
        auto colored_pixels = [&](bool yellow) {
            const auto image = capture(window); int count = 0;
            const int stride = image->ld() ? image->ld() : image->data_w()*3;
            auto colored=[&](int x,int y) {
                const auto* pixel=reinterpret_cast<const unsigned char*>(image->data()[0])+y*stride+x*3;
                return yellow ? pixel[0]>240 && pixel[1]>240 && pixel[2]<30 : pixel[0]>120 && pixel[1]<50 && pixel[2]<50;
            };
            // Black LCD text legitimately has single-pixel RGB fringes. Require
            // a real 2x2 color area so those edges cannot masquerade as authored ink.
            for(int y=0;y+1<image->data_h();++y) for(int x=0;x+1<image->data_w();++x)
                if(colored(x,y) && colored(x+1,y) && colored(x,y+1) && colored(x+1,y+1)) ++count;
            return count;
        };
        CharacterFormatPatch appearance; appearance.color = 0xc00000; paint(appearance);
        require(colored_pixels(false) > 5,"Paint-only text color retained stale cached pixels");
        appearance = {}; appearance.highlight = 0xffff00; paint(appearance);
        require(colored_pixels(true) > 30,"Paint-only highlight retained stale cached pixels");
        appearance = {}; appearance.underline = TextLine::double_line; appearance.strike = TextLine::single;
        appearance.script = ScriptPosition::superscript; paint(appearance);
        // Every new paint-only effect must invalidate cached line pixels too.
        appearance = {}; appearance.underline_color = 0x0070c0; paint(appearance);
        appearance = {}; appearance.shadow = true; paint(appearance);
        appearance = {}; appearance.outline = true; paint(appearance);
        appearance = {}; appearance.emboss = true; paint(appearance);
        view->editor().select({{{1,0}},{{1,3}}}); view->editor().clear_character_formatting();
        view->editor().select({{{1,3}},{{1,3}}}); ready(*session); view->refresh(); compare_full(window);
        const auto cleared=view->editor().character_format();
        require(cleared.color==automatic_color && cleared.highlight==automatic_color,"Clear formatting retained authored color properties");
        if(colored_pixels(false) || colored_pixels(true)) {
            auto image=capture(window); fl_write_png((window.capture_prefix+"-cleared.png").c_str(),image.get());
            const auto ink=view->editor().character_format();
            std::cerr<<"Clear appearance: red="<<colored_pixels(false)<<" yellow="<<colored_pixels(true)
                     <<" model color="<<*ink.color<<" highlight="<<*ink.highlight<<'\n';
        }
        require(colored_pixels(false) == 0 && colored_pixels(true) == 0,"Clearing appearance left old colored pixels");
        const auto canonical = session->result();
        view->select_all(); compare_full(window); check_selection(*view, window, std::string(argv[2]) + "-light.png");
        view->dark_workspace(true); view->selection_color(fl_rgb_color(71, 116, 168));
        view->refresh(); compare_full(window); check_selection(*view, window, std::string(argv[2]) + "-dark.png");
        // A custom pale selection must choose dark text instead of forcing white.
        view->selection_color(fl_rgb_color(201, 222, 245));
        view->refresh(); compare_full(window); check_selection(*view, window, std::string(argv[2]) + "-pale.png");
        require(view->cached_bytes() <= 16 * 1024 * 1024, "Selection palette exceeded the shared raster cache limit");
        require(session->result() == canonical, "Selection colors changed canonical layout");
        view->select({{{1, 0}}, {{1, 0}}}); compare_full(window);
        view->insert_table(2, 2);
        ready(*session); view->refresh(); compare_full(window);
        require(!view->layout()->pages[0].cells.empty(), "Inserted table has no visible grid");
        view->insert_text("Cell\nSecond");
        ready(*session); view->refresh(); compare_full(window);
        const auto cell_story=paragraph_story(*document->snapshot(),view->selected_paragraph());
        const auto table_id=find_story(*document->snapshot(),cell_story).owner;
        document->edit("Table fill and borders",[&](Edit& edit) {
            edit.set_cell_shading(cell_story,{0xffeecc,0x336699,ShadingPattern::cross});
            edit.format_table_borders(table_id,{0,0,2,2},BorderScope::outside,CellBorder{BorderLine::double_line,40,0x336699});
        });
        ready(*session); view->refresh(); compare_full(window);
        const auto old_cells=view->layout()->pages[0].cells;
        document->edit("Border paint only",[&](Edit& edit) { edit.format_table_borders(table_id,{0,0,2,2},BorderScope::outside,CellBorder{BorderLine::dashed,20,0xc00000}); });
        ready(*session); view->refresh(); require(view->layout()->pages[0].cells==old_cells,"Border-only test changed cell layout"); compare_full(window);
        document->undo(); ready(*session); view->refresh(); compare_full(window);
        document->undo(); ready(*session); view->refresh(); compare_full(window);
        document->edit("Clockwise cell text",[&](Edit& edit) { edit.set_cell_text_direction(cell_story,CellTextDirection::clockwise); });
        ready(*session); view->refresh(); compare_full(window);
        const auto oriented_caret=view->selection(); view->editor().select_all(); view->refresh(); compare_full(window);
        check_selection(*view,window,std::string(argv[2])+"-rotated-selection.png"); view->select(oriented_caret); compare_full(window);
        document->edit("Counterclockwise cell text",[&](Edit& edit) { edit.set_cell_text_direction(cell_story,CellTextDirection::counterclockwise); });
        ready(*session); view->refresh(); compare_full(window);
        document->edit("Clipped rotated row",[&](Edit& edit) { edit.set_table_row_height(table_id,0,{RowHeightRule::exact,500}); });
        ready(*session); view->refresh(); compare_full(window);
        for(int count=0;count<3;++count) { document->undo(); ready(*session); view->refresh(); compare_full(window); }
        view->editable(false); compare_full(window); view->editable(true); compare_full(window);
        view->insert_table_row(true);
        ready(*session); view->refresh(); compare_full(window);
        document->undo();
        ready(*session); view->refresh(); compare_full(window);
        view->insert_table_column(false);
        ready(*session); view->refresh(); compare_full(window);
        document->undo();
        ready(*session); view->refresh(); compare_full(window);
        view->insert_table(1, 1); view->insert_text("Nested");
        ready(*session); view->refresh(); compare_full(window);
        document->undo(); document->undo();
        ready(*session); view->refresh(); compare_full(window);
        view->editor().select_all(); view->refresh(); compare_full(window);
        view->editor().select({view->selection().first, view->selection().first});
        view->remove_table();
        ready(*session); view->refresh(); compare_full(window);
        document->undo();
        ready(*session); view->refresh(); compare_full(window);
        window.hide();
        // Inspect mixed cell sizes through the actual native high-DPI image path.
        auto cells = std::make_shared<Document>();
        cells->edit("Mixed cell ink", [](Edit& edit) {
            edit.insert({1,0},"Verder veel beter");
            const auto t = edit.insert_table(body_story,1,1,3);
            const auto ids = find_table(edit.state(),t).cells;
            const auto p = find_story(edit.state(),ids[0]).blocks.front().id;
            const std::string text="Dit is een tabel. Ja, dit is het nog niet.\nDus we hebben denk ik een dingetje.\nIk vermoed dat het samenhangt met de tekst in cel\n2.";
            edit.insert({p,0},text);
            edit.format_characters(p,0,text.size(),{{},260});
            edit.insert({find_story(edit.state(),ids[1]).blocks.front().id,0},"Ja, een tabel ja.");
        });
        auto cells_session=std::make_shared<LayoutSession>(cells,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
        ready(*cells_session);
        const auto first_cell_line=cells_session->result()->pages[0].lines[1];
        cells->edit("Baseline at tile boundary",[&](Edit& edit) {
            auto style=find_paragraph(edit.state(),1).style;
            style.layout.space_after=static_cast<Twips>(std::llround(11520-first_cell_line.baseline));
            edit.set_style(1,style);
        });
        ready(*cells_session);
        DamageWindow cells_window(900,400,"Mixed cell ink"); cells_window.capture_prefix=std::string(argv[2])+"-cells";
        auto* cells_view=new Fl_Paged_Writer_View(10,10,880,380,cells_session);
        cells_view->editable(false);
        cells_window.end(); cells_window.canvas=cells_view->child(0);
        cells_window.show(); cells_view->refresh(); Fl::check();
        Fl::focus(nullptr); cells_window.canvas->handle(FL_UNFOCUS); Fl::flush();
        for(int scroll=650;scroll<654;++scroll) {
            cells_view->scroll_to(0,scroll); Fl::flush();
            const auto cells_picture=capture(cells_window);
            require(fl_write_png((cells_window.capture_prefix+"-"+std::to_string(scroll)+".png").c_str(),cells_picture.get())==0,
                "Cannot write mixed-cell capture");
            std::cout<<"Native display density "<<Fl::screen_scale(cells_window.screen_num())<<'\n';
            PageRenderer cell_renderer; cell_renderer.text_antialias(TextAntialias::subpixel_rgb);
            const auto cells_page=cells_view->page_rectangle(0);
            const auto direct=cell_renderer.rasterize(*cells_view->layout(),0,
                (cells_window.canvas->x()-std::round(cells_page.x))*15,
                (cells_window.canvas->y()-std::round(cells_page.y))*15,
                cells_picture->data_w(),cells_picture->data_h(),double(cells_picture->data_w())/cells_window.canvas->w()/15);
            std::ofstream direct_file(cells_window.capture_prefix+"-direct.ppm",std::ios::binary);
            direct_file<<"P6\n"<<direct.width<<' '<<direct.height<<"\n255\n";
            direct_file.write(reinterpret_cast<const char*>(direct.rgb.data()),direct.rgb.size());
            // Compare ink quantity with an untiled production raster, independently
            // of a full widget redraw which would repeat the same tile-stretch bug.
            const auto& cell_line=cells_view->layout()->pages[0].lines[1];
            const double density=double(cells_picture->data_w())/cells_window.canvas->w();
            const double page_x=std::round(cells_page.x)-cells_window.canvas->x();
            const double page_y=std::round(cells_page.y)-cells_window.canvas->y();
            const int ink_left=static_cast<int>(std::ceil((page_x+cell_line.left/15)*density));
            const int ink_right=static_cast<int>(std::ceil((page_x+(cell_line.left+cell_line.width)/15)*density));
            const int ink_top=static_cast<int>(std::floor((page_y+cell_line.top/15)*density))-2;
            const int ink_bottom=static_cast<int>(std::ceil((page_y+(cell_line.top+cell_line.height)/15)*density))+2;
            require(ink_left>=0 && ink_right<=direct.width && ink_top>=0 && ink_bottom<=direct.height,
                "Mixed-cell ink reference is outside the test window");
            const int cells_stride=cells_picture->ld() ? cells_picture->ld() : cells_picture->data_w()*3;
            std::uint64_t native_ink=0, direct_ink=0;
            for(int y=ink_top;y<ink_bottom;++y) for(int x=ink_left;x<ink_right;++x) {
                const auto* actual=reinterpret_cast<const unsigned char*>(cells_picture->data()[0])+y*cells_stride+x*3;
                const auto* expected=direct.rgb.data()+(y*direct.width+x)*3;
                for(int channel=0;channel<3;++channel) { native_ink+=255-actual[channel]; direct_ink+=255-expected[channel]; }
            }
            std::cout<<"Tile seam ink "<<native_ink<<'/'<<direct_ink<<'\n';
            require(direct_ink>10000 && native_ink>=direct_ink*.98 && native_ink<=direct_ink*1.02,
                "Native tile boundary clips or stretches cell text compared with untiled raster");
        }
        cells_window.hide();
        // Exact-at-natural-height changes only clipping. Matching glyph metrics
        // must not make the viewport reuse unclipped shadow pixels from its tiles.
        auto clipped=std::make_shared<Document>();
        const auto em=static_cast<Twips>(FontFace(bytes).units_per_em());
        clipped->edit("Clipping-only reference",[&](Edit& edit) {
            edit.insert({1,0},"g"); auto style=find_paragraph(edit.state(),1).style;
            style.character.size=em; style.character.shadow=true; edit.set_style(1,style);
        });
        auto clipping_session=std::make_shared<LayoutSession>(clipped,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
        ready(*clipping_session);
        const auto natural_line=clipping_session->result()->pages[0].lines[0];
        const auto exact=static_cast<Twips>(std::llround(natural_line.height));
        require(std::abs(natural_line.height-exact)<.00001,"Pinned em fixture needs an integer natural height");
        DamageWindow clipping_window(650,430,"Exact line repaint"); clipping_window.capture_prefix=std::string(argv[2])+"-exact";
        auto* clipping_view=new Fl_Paged_Writer_View(10,10,630,410,clipping_session);
        clipping_window.end(); clipping_window.canvas=clipping_view->child(0);
        clipping_window.show(); clipping_view->refresh(); Fl::check();
        Fl::focus(nullptr); clipping_window.canvas->handle(FL_UNFOCUS); Fl::flush();
        const auto unclipped=capture(clipping_window);
        clipped->edit("Exact natural box",[&](Edit& edit) {
            auto style=find_paragraph(edit.state(),1).style; style.layout.line_spacing={LineSpacingRule::exact,exact}; edit.set_style(1,style);
        });
        ready(*clipping_session); clipping_view->refresh(); Fl::flush();
        const auto& exact_line=clipping_session->result()->pages[0].lines[0];
        require(exact_line.height==natural_line.height && exact_line.baseline==natural_line.baseline && exact_line.clip_to_line,
            "Clipping-only reference changed glyph geometry");
        require(!equal(*unclipped,*capture(clipping_window)),"Exact clipping retained stale shadow tiles");
        compare_full(clipping_window);
        clipped->undo(); ready(*clipping_session); clipping_view->refresh(); Fl::flush();
        require(equal(*unclipped,*capture(clipping_window)),"Undo did not restore unclipped shadow pixels");
        clipping_window.hide();
        std::cout << "Typing damage " << typing_area << '/' << window.canvas->w() * window.canvas->h()
                  << " logical pixels; retained RGB " << retained_bytes << '/' << cached << " bytes\n";
        std::cout << "PASS retained pending page, partial typing clips, tile reuse, offscreen/idle no-op and exact repaint after reflow/history\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
