// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/fields.h>
#include <cairo.h>
#include <cairo-ft.h>
#include <cairo-pdf.h>
#include <hb.h>
#include <hb-ot.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Line {
    std::string text;
    std::vector<cairo_glyph_t> glyphs;
    std::vector<cairo_text_cluster_t> clusters;
    cairo_text_cluster_flags_t flags{};
    double size;
};

// Font backing follows Cairo's actual last reference, including scaled-font
// caches; it must not die when the small Font wrapper leaves scope.
struct FontBacking {
    hb_blob_t* bytes = nullptr;
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    ~FontBacking() {
        if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
        if (bytes) hb_blob_destroy(bytes);
    }
};
static cairo_user_data_key_t font_backing_key;

// goal: Own one immutable HB font and an FT/Cairo font face over identical bytes.
// pre: Explicit pinned font, one thread; all Cairo contexts die before this object.
// result: Every drawing backend consumes the same glyph IDs and positions.
// internals: HB owns mapped bytes; Cairo user data retains the FT face and bytes
//            until its actual last reference, including scaled-font caches.
struct Font {
    std::unique_ptr<hb_blob_t, decltype(&hb_blob_destroy)> blob{nullptr, hb_blob_destroy};
    std::unique_ptr<hb_face_t, decltype(&hb_face_destroy)> face{nullptr, hb_face_destroy};
    std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)> font{nullptr, hb_font_destroy};
    std::unique_ptr<cairo_font_face_t, decltype(&cairo_font_face_destroy)> cairo{nullptr, cairo_font_face_destroy};
    explicit Font(const char* file);
    ~Font() = default;
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;
};

// Keep both parsers on face zero of the same blob and compare physical units.
Font::Font(const char* file) {
    blob.reset(hb_blob_create_from_file_or_fail(file));
    require(bool(blob), "Cannot map font");
    face.reset(hb_face_create(blob.get(), 0));
    font.reset(hb_font_create(face.get()));
    hb_ot_font_set_funcs(font.get());
    const auto upem = hb_face_get_upem(face.get());
    hb_font_set_scale(font.get(), upem, upem);
    auto backing = std::make_unique<FontBacking>();
    backing->bytes = hb_blob_reference(blob.get());
    require(FT_Init_FreeType(&backing->library) == 0, "FT init failed");
    unsigned length = 0;
    auto* bytes = hb_blob_get_data(blob.get(), &length);
    require(FT_New_Memory_Face(backing->library, reinterpret_cast<const FT_Byte*>(bytes), length, 0, &backing->face) == 0,
            "Cannot read FT face");
    require(backing->face->units_per_EM == upem, "Font units disagree");
    cairo.reset(cairo_ft_font_face_create_for_ft_face(backing->face, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP));
    require(cairo_font_face_status(cairo.get()) == CAIRO_STATUS_SUCCESS, "Cannot create Cairo font");
    require(cairo_font_face_set_user_data(cairo.get(), &font_backing_key, backing.get(),
        [](void* data) { delete static_cast<FontBacking*>(data); }) == CAIRO_STATUS_SUCCESS, "Cannot retain font backing");
    backing.release();
}

// Form one directed run once. Clusters are stored in logical UTF-8 order while
// glyphs stay in visual order; Cairo's BACKWARD flag associates RTL text correctly.
Line shape(Font& font, std::string text, double size, double x, double y, bool rtl = false) {
    fltk_writer::grapheme_boundaries(text);
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
    hb_buffer_set_direction(buffer.get(), rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
    hb_buffer_set_script(buffer.get(), rtl ? HB_SCRIPT_HEBREW : HB_SCRIPT_LATIN);
    hb_buffer_set_language(buffer.get(), hb_language_from_string(rtl ? "he" : "nl", -1));
    hb_buffer_set_cluster_level(buffer.get(), HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_buffer_add_utf8(buffer.get(), text.data(), static_cast<int>(text.size()), 0, static_cast<int>(text.size()));
    hb_shape(font.font.get(), buffer.get(), nullptr, 0);
    unsigned count = 0;
    const auto* info = hb_buffer_get_glyph_infos(buffer.get(), &count);
    const auto* pos = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
    Line line{std::move(text), {}, {}, rtl ? CAIRO_TEXT_CLUSTER_FLAG_BACKWARD : cairo_text_cluster_flags_t(0), size};
    const double scale = size / hb_face_get_upem(font.face.get());
    struct Group { unsigned byte; int glyphs; };
    std::vector<Group> groups;
    for (unsigned i = 0; i < count; ++i) {
        require(info[i].codepoint != 0, "Missing glyph cannot be silently exported");
        line.glyphs.push_back({info[i].codepoint, x + pos[i].x_offset * scale, y - pos[i].y_offset * scale});
        x += pos[i].x_advance * scale;
        y -= pos[i].y_advance * scale;
        if (!groups.empty() && groups.back().byte == info[i].cluster) ++groups.back().glyphs;
        else groups.push_back({info[i].cluster, 1});
    }
    if (rtl) std::reverse(groups.begin(), groups.end());
    for (std::size_t i = 0; i < groups.size(); ++i) {
        const auto end = i + 1 < groups.size() ? groups[i + 1].byte : static_cast<unsigned>(line.text.size());
        require(end > groups[i].byte, "Invalid logical cluster order");
        line.clusters.push_back({static_cast<int>(end - groups[i].byte), groups[i].glyphs});
    }
    return line;
}

// Both image and PDF backends receive this exact display list; no text API is
// allowed to perform its own shaping/reflow. Graphics test vectors and image data.
void draw(cairo_t* cr, Font& font, const std::vector<Line>& lines) {
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_paint(cr);
    cairo_set_font_face(cr, font.cairo.get());
    std::unique_ptr<cairo_font_options_t, decltype(&cairo_font_options_destroy)>
        options(cairo_font_options_create(), cairo_font_options_destroy);
    cairo_font_options_set_hint_metrics(options.get(), CAIRO_HINT_METRICS_OFF);
    cairo_font_options_set_hint_style(options.get(), CAIRO_HINT_STYLE_NONE);
    cairo_set_font_options(cr, options.get());
    cairo_set_source_rgb(cr, .08, .10, .15);
    for (const auto& line : lines) {
        cairo_set_font_size(cr, line.size);
        cairo_show_text_glyphs(cr, line.text.data(), static_cast<int>(line.text.size()),
            line.glyphs.data(), static_cast<int>(line.glyphs.size()), line.clusters.data(),
            static_cast<int>(line.clusters.size()), line.flags);
    }
    cairo_set_source_rgb(cr, .15, .35, .6);
    cairo_set_line_width(cr, .75);
    cairo_rectangle(cr, 54, 240, 200, 55);
    cairo_stroke(cr);
    cairo_move_to(cr, 54, 310);
    cairo_line_to(cr, 540, 310);
    cairo_stroke(cr);
    auto* image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 2, 2);
    require(cairo_surface_status(image) == CAIRO_STATUS_SUCCESS, "Image allocation failed");
    auto* pixels = reinterpret_cast<std::uint32_t*>(cairo_image_surface_get_data(image));
    pixels[0] = 0xFFFF0000;
    pixels[1] = 0xFF00FF00;
    pixels[2] = 0xFF0000FF;
    pixels[3] = 0xFFFFFFFF;
    cairo_surface_mark_dirty(image);
    cairo_save(cr);
    cairo_translate(cr, 280, 245);
    cairo_scale(cr, 20, 20);
    cairo_set_source_surface(cr, image, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_paint(cr);
    cairo_restore(cr);
    cairo_surface_destroy(image);
    require(cairo_status(cr) == CAIRO_STATUS_SUCCESS, cairo_status_to_string(cairo_status(cr)));
}

// Keep image output independent of optional Cairo PNG codecs. PPM is converted
// only by external verification tooling; no image encoding is reimplemented here.
void write_ppm(cairo_surface_t* surface, const std::filesystem::path& path) {
    cairo_surface_flush(surface);
    const auto width = cairo_image_surface_get_width(surface);
    const auto height = cairo_image_surface_get_height(surface);
    const auto stride = cairo_image_surface_get_stride(surface);
    const auto* bytes = cairo_image_surface_get_data(surface);
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = 0; y < height; ++y) {
        const auto* row = reinterpret_cast<const std::uint32_t*>(bytes + y * stride);
        for (int x = 0; x < width; ++x) {
            const char pixel[] = {char((row[x] >> 16) & 255), char((row[x] >> 8) & 255), char(row[x] & 255)};
            out.write(pixel, 3);
        }
    }
    require(bool(out), "Image reference write failed");
}

// Produce positioned-output artifacts, not an automatic paginator. All page
// placement is explicit and the source strings are synthetic and font-qualified.
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Usage: rendering-probe font output-directory");
        require(std::string(fltk_writer::unicode_version()) == "18.0.0", "Unicode version mismatch");
        Font font(argv[1]);
        require(cairo_font_face_status(font.cairo.get()) == CAIRO_STATUS_SUCCESS, "Cairo font face failed");
        std::filesystem::path directory(argv[2]);
        std::filesystem::create_directories(directory);
        fltk_writer::Document document;
        fltk_writer::FieldId page_field = 0, total_field = 0;
        document.edit("Synthetic page fields", [&](fltk_writer::Edit& edit) {
            page_field = edit.add_field(fltk_writer::FieldKind::page, {{1, 0}});
            total_field = edit.add_field(fltk_writer::FieldKind::num_pages, {{1, 0}});
        });
        const auto snapshot = document.snapshot();
        fltk_writer::FieldLayout layout{snapshot->revision, 2, {1, 1}, {}};
        auto footer = [&] {
            return "Page " + fltk_writer::evaluate_field(*snapshot, page_field, &layout).text + " of " +
                fltk_writer::evaluate_field(*snapshot, total_field, &layout).text;
        };
        std::vector<Line> lines;
        lines.push_back(shape(font, "Typelior - positioned PDF reference", 18, 54, 65));
        lines.push_back(shape(font, "AV kerning | Cafe\xCC\x81 | office | UTF-8", 12, 54, 100));
        lines.push_back(shape(font, "A combining accent retains its original Unicode text.", 11, 54, 127));
        lines.push_back(shape(font, "Hebrew logical text:", 11, 54, 158));
        lines.push_back(shape(font, "\xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D", 16, 54, 187, true));
        lines.push_back(shape(font, "Vector box and embedded synthetic image", 11, 54, 222));
        lines.push_back(shape(font, footer(), 10, 470, 800));
        const auto file = (directory / "reference.pdf").string();
        std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)>
            pdf(cairo_pdf_surface_create(file.c_str(), snapshot->page.width / 20., snapshot->page.height / 20.), cairo_surface_destroy);
        std::unique_ptr<cairo_t, decltype(&cairo_destroy)> context(cairo_create(pdf.get()), cairo_destroy);
        draw(context.get(), font, lines);
        cairo_show_page(context.get());
        layout.occurrence = {2, 2};
        auto second = std::vector<Line>{shape(font, "Typelior - second page", 18, 54, 65),
            shape(font, footer(), 10, 470, 800)};
        draw(context.get(), font, second);
        cairo_show_page(context.get());
        cairo_surface_finish(pdf.get());
        require(cairo_surface_status(pdf.get()) == CAIRO_STATUS_SUCCESS, "PDF output failed");
        std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)>
            image(cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                static_cast<int>(std::ceil(snapshot->page.width / 20. * 150 / 72)),
                static_cast<int>(std::ceil(snapshot->page.height / 20. * 150 / 72))), cairo_surface_destroy);
        std::unique_ptr<cairo_t, decltype(&cairo_destroy)> raster(cairo_create(image.get()), cairo_destroy);
        cairo_scale(raster.get(), 150. / 72, 150. / 72);
        draw(raster.get(), font, lines);
        write_ppm(image.get(), directory / "direct.ppm");
        std::cout << "PASS Cairo " << cairo_version_string() << ": same positioned glyphs to image and two-page PDF\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
