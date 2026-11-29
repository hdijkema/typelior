// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/document.h>
#include <hb.h>
#include <hb-ot.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Glyph {
    std::uint32_t id;
    std::uint32_t cluster; // UTF-8 byte offset, never a glyph/caret index.
    std::int32_t advance;
    std::int32_t x_offset;
    std::int32_t y_offset;
};

// goal: Own independent HB and FreeType views of the exact same font bytes.
// pre: Explicit local test font path; use on one thread only.
// result: Unhinted OpenType design metrics; RAII closes faces before library/blob.
// internals: HB maps the font file, FT_New_Memory_Face borrows that blob's bytes;
//            FT is used only for verification/rasterization, not HB metrics.
struct Font {
    std::unique_ptr<hb_blob_t, decltype(&hb_blob_destroy)> blob{nullptr, hb_blob_destroy};
    std::unique_ptr<hb_face_t, decltype(&hb_face_destroy)> face{nullptr, hb_face_destroy};
    std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)> font{nullptr, hb_font_destroy};
    FT_Library library = nullptr;
    FT_Face ft = nullptr;
    explicit Font(const char* path);
    ~Font();
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;
};

// Both libraries must report the same units-per-em; no system font substitution.
Font::Font(const char* path) {
    blob.reset(hb_blob_create_from_file_or_fail(path));
    require(bool(blob), "Font cannot be opened");
    face.reset(hb_face_create(blob.get(), 0));
    require(hb_face_get_glyph_count(face.get()) != 0, "Font has no glyphs");
    font.reset(hb_font_create(face.get()));
    hb_ot_font_set_funcs(font.get());
    const auto upem = hb_face_get_upem(face.get());
    hb_font_set_scale(font.get(), upem, upem);
    require(FT_Init_FreeType(&library) == 0, "FreeType initialization failed");
    unsigned length = 0;
    const auto* data = hb_blob_get_data(blob.get(), &length);
    if (FT_New_Memory_Face(library, reinterpret_cast<const FT_Byte*>(data), length, 0, &ft) != 0) {
        FT_Done_FreeType(library);
        library = nullptr;
        throw std::runtime_error("FreeType cannot open test font bytes");
    }
    if (ft->units_per_EM != upem) {
        FT_Done_Face(ft);
        FT_Done_FreeType(library);
        ft = nullptr;
        library = nullptr;
        throw std::runtime_error("Font parsers disagree on units-per-em");
    }
}

Font::~Font() {
    if (ft) FT_Done_Face(ft);
    if (library) FT_Done_FreeType(library);
}

// Form exactly one explicitly directed script run. Paragraph bidi/itemization,
// fallback and line breaking are deliberately not guessed by this experiment.
std::vector<Glyph> shape(Font& font, const std::string& text, hb_direction_t direction,
                         hb_script_t script, const char* language, const char* feature = nullptr) {
    fltk_writer::grapheme_boundaries(text); // Reject malformed UTF-8 before shaping.
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
    hb_buffer_set_cluster_level(buffer.get(), HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_buffer_set_direction(buffer.get(), direction);
    hb_buffer_set_script(buffer.get(), script);
    hb_buffer_set_language(buffer.get(), hb_language_from_string(language, -1));
    hb_buffer_add_utf8(buffer.get(), text.data(), static_cast<int>(text.size()), 0, static_cast<int>(text.size()));
    hb_feature_t setting{};
    if (feature) require(hb_feature_from_string(feature, -1, &setting), "Bad feature in probe");
    const char* shapers[] = {"ot", nullptr};
    require(hb_shape_full(font.font.get(), buffer.get(), feature ? &setting : nullptr, feature ? 1 : 0, shapers),
            "OpenType shaping failed");
    require(hb_buffer_allocation_successful(buffer.get()), "Shaping allocation failed");
    unsigned count = 0;
    const auto* infos = hb_buffer_get_glyph_infos(buffer.get(), &count);
    const auto* positions = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
    std::vector<Glyph> result;
    for (unsigned i = 0; i < count; ++i)
        result.push_back({infos[i].codepoint, infos[i].cluster, positions[i].x_advance,
                          positions[i].x_offset, positions[i].y_offset});
    return result;
}

std::int64_t advance(const std::vector<Glyph>& glyphs) {
    std::int64_t value = 0;
    for (const auto& glyph : glyphs) value += glyph.advance;
    return value;
}

// Verify nominal metrics with a second parser and rasterize a formed glyph. Pixel
// size affects only the rasterizer: the canonical HB advance remains design units.
void metrics_and_raster(Font& font) {
    hb_codepoint_t glyph = 0;
    require(hb_font_get_nominal_glyph(font.font.get(), 'A', &glyph), "A is unavailable");
    require(FT_Load_Glyph(font.ft, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING) == 0, "Glyph load failed");
    require(hb_font_get_glyph_h_advance(font.font.get(), glyph) == font.ft->glyph->metrics.horiAdvance,
            "Unhinted nominal advances differ");
    const auto run = shape(font, "AV", HB_DIRECTION_LTR, HB_SCRIPT_LATIN, "nl");
    for (unsigned pixel_size : {16u, 32u}) {
        require(FT_Set_Pixel_Sizes(font.ft, 0, pixel_size) == 0, "Raster size failed");
        require(FT_Load_Glyph(font.ft, glyph, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP) == 0, "Raster glyph load failed");
        require(FT_Render_Glyph(font.ft->glyph, FT_RENDER_MODE_NORMAL) == 0, "Rasterization failed");
        require(font.ft->glyph->bitmap.width && font.ft->glyph->bitmap.rows, "Empty A bitmap");
        require(advance(shape(font, "AV", HB_DIRECTION_LTR, HB_SCRIPT_LATIN, "nl")) == advance(run),
                "Display scale changed authored advance");
    }
    const auto unkerned = shape(font, "AV", HB_DIRECTION_LTR, HB_SCRIPT_LATIN, "nl", "kern=0");
    require(advance(run) < advance(unkerned), "Pinned font AV kerning was not applied");
    const auto upem = hb_face_get_upem(font.face.get());
    std::cout << "AV advance: " << advance(run) << " design units; "
              << (double(advance(run)) * 220 / upem) << " twips at 11 pt\n";
}

// Assert cluster attachment and RTL ordering only for explicitly supplied runs.
// Unknown glyph zero is surfaced as a missing-font case, never silently accepted.
void unicode_runs(Font& font) {
    const std::string combining = "e\xCC\x81";
    const auto marks = shape(font, combining, HB_DIRECTION_LTR, HB_SCRIPT_LATIN, "nl");
    require(!marks.empty(), "Combining text disappeared");
    for (const auto& glyph : marks)
        require(glyph.id && glyph.cluster == 0, "Combining sequence lost cluster attachment");
    const std::string hebrew = "\xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D";
    const auto rtl = shape(font, hebrew, HB_DIRECTION_RTL, HB_SCRIPT_HEBREW, "he");
    require(rtl.size() == 4 && rtl.front().cluster == 6 && rtl.back().cluster == 0, "RTL run ordering wrong");
    for (const auto& glyph : rtl) require(glyph.id != 0, "Pinned font lacks Hebrew glyph");
    const auto missing = shape(font, "\xF4\x8F\xBF\xBF", HB_DIRECTION_LTR, HB_SCRIPT_LATIN, "nl");
    require(missing.size() == 1 && missing[0].id == 0, "Missing glyph was not exposed");
    bool rejected = false;
    try { shape(font, "\xC0\xAF", HB_DIRECTION_LTR, HB_SCRIPT_LATIN, "nl"); }
    catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Malformed UTF-8 reached shaping");
    std::cout << "Combining glyphs: " << marks.size() << "; Hebrew RTL clusters: ";
    for (const auto& glyph : rtl) std::cout << glyph.cluster << ' ';
    std::cout << "; missing glyph detected\n";
}

// Explicit font arguments and failures make the headless experiment reproducible;
// no platform font lookup, GUI, file writing or Word runtime is involved.
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Usage: typelior-typography-probe <pinned-font.ttf>");
        Font font(argv[1]);
        int major = 0, minor = 0, patch = 0;
        FT_Library_Version(font.library, &major, &minor, &patch);
        require(major == 2 && minor == 15 && patch == 0, "Probe requires pinned FreeType 2.15.0");
        require(std::string_view(hb_version_string()) == "15.2.0", "Probe requires pinned HarfBuzz 15.2.0");
        std::cout << "FreeType " << major << '.' << minor << '.' << patch << "; ";
        std::cout << "HarfBuzz " << hb_version_string() << "; font " << font.ft->family_name
                  << "; UPEM " << font.ft->units_per_EM << '\n';
        char version[256]{};
        unsigned version_size = sizeof(version);
        hb_ot_name_get_utf8(font.face.get(), HB_OT_NAME_ID_VERSION_STRING,
                            hb_language_from_string("en", -1), &version_size, version);
        std::cout << "Font version: " << version << '\n';
        metrics_and_raster(font);
        unicode_runs(font);
        std::cout << "PASS font metrics, shaping, clusters and raster scale independence\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
