// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/shaping.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <thread>

using namespace fltk_writer;
namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
template<class Exception, class Action>
void rejects(Action action) {
    try { action(); }
    catch (const Exception&) { return; }
    throw std::runtime_error("Expected rejection was absent");
}
double advance(const ShapedRun& run) {
    double sum = 0;
    for (const auto& glyph : run.glyphs) sum += glyph.advance_x;
    return sum;
}

// Own a copied font and verify physical metrics/cluster contracts independently
// of screen pixels or the lifetime of the caller's original font buffer.
void scenarios(const char* path) {
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Cannot open pinned font");
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    FontFace face(bytes);
    require(face.bytes().data() != bytes.data(), "Font borrowed caller-owned storage");
    require(std::equal(bytes.begin(), bytes.end(), face.bytes().begin(), face.bytes().end()), "Font bytes changed");
    require(face.units_per_em() == 2048 && face.index() == 0, "Wrong pinned font identity");
    std::fill(bytes.begin(), bytes.end(), 0);
    const auto av = shape_run(face, "AV", 220);
    require(std::abs(advance(av) - 289.39453125) < 1e-8, "Pinned kerning/physical advance changed");
    require(advance(av) < advance(shape_run(face, "A", 220)) + advance(shape_run(face, "V", 220)), "Kerning missing");
    require(av.ascender > 0 && av.descender < 0 && av.missing_clusters.empty(), "Invalid font metrics/coverage");
    require(std::abs(advance(shape_run(face, "AV", 440)) - 2 * advance(av)) < 1e-8, "Authored size does not scale physically");
    const auto accent = shape_run(face, "e\xCC\x81", 220);
    require(accent.text == "e\xCC\x81" && accent.glyphs.size() == 1 && accent.glyphs[0].cluster == 0,
            "Combining text or cluster association changed");
    require(accent.graphemes == std::vector<std::size_t>{0, 3}, "Combining navigation boundary split");
    RunProperties rtl{RunDirection::right_to_left, "Hebr", "he"};
    const auto hebrew = shape_run(face, "\xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D", 220, rtl);
    require(hebrew.glyphs.size() == 4 && hebrew.glyphs.front().cluster == 6 && hebrew.glyphs.back().cluster == 0,
            "RTL glyph/logical-byte ordering changed");
    const auto missing = shape_run(face, "\xF4\x8F\xBF\xBF", 220);
    require(missing.missing_clusters == std::vector<std::size_t>{0} && missing.glyphs[0].id == 0,
            "Missing coverage was silently hidden/substituted");
    const auto empty = shape_run(face, "", 220);
    require(empty.glyphs.empty() && empty.graphemes == std::vector<std::size_t>{0}, "Empty run contract changed");
    rejects<std::invalid_argument>([&] { shape_run(face, "\xFF", 220); });
    rejects<std::invalid_argument>([&] { shape_run(face, "text\nline", 220); });
    rejects<std::invalid_argument>([&] { shape_run(face, "text\ttab", 220); });
    rejects<std::invalid_argument>([&] { shape_run(face, "text", 0); });
    rejects<std::invalid_argument>([&] { shape_run(face, "text", 220, {RunDirection::left_to_right, "", "nl"}); });
    rejects<std::invalid_argument>([&] { FontFace invalid(bytes); });
    rejects<std::invalid_argument>([&] { FontFace invalid(face.bytes(), 1); });
    // Worker calls share immutable font data but allocate separate native buffers.
    // Compare owned output after both threads finish and caller storage is erased.
    bool first_ok = false, second_ok = false;
    auto worker = [&](bool& okay) {
        try {
            const auto copy = face;
            const auto shaped = shape_run(copy, "AV", 220);
            okay = shaped.glyphs == av.glyphs && shaped.text == av.text;
        } catch (...) { okay = false; }
    };
    std::thread first(worker, std::ref(first_ok));
    std::thread second(worker, std::ref(second_ok));
    first.join();
    second.join();
    require(first_ok && second_ok, "Shared immutable font produced inconsistent worker output");
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Supply pinned font file");
        scenarios(argv[1]);
        std::cout << "PASS installed headless shaping: owned font bytes, kerning, twips, Unicode/RTL clusters and worker isolation\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
