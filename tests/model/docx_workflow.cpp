// SPDX-License-Identifier: LGPL-3.0-or-later
#include "checkpoint_codec.h"
#include "docx_files.h"
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>

using namespace turjan;
using namespace typelior;
namespace fs = std::filesystem;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <class Exception, class Action>
void rejects(Action action, const char* message) {
    try { action(); }
    catch (const Exception&) { return; }
    throw std::runtime_error(message);
}

std::string read_text(const fs::path& path) {
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

void write_text(const fs::path& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}

// A stored (uncompressed) ZIP lets the test author exact XML without an archive library.
std::vector<std::uint8_t> stored_zip(const std::map<std::string, std::string>& parts) {
    static const auto crc_table = [] {
        std::array<std::uint32_t, 256> table{};
        for (std::uint32_t n = 0; n < 256; ++n) {
            auto c = n;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            table[n] = c;
        }
        return table;
    }();
    std::vector<std::uint8_t> out, directory;
    const auto put = [](std::vector<std::uint8_t>& v, std::uint64_t value, int bytes) {
        for (int i = 0; i < bytes; ++i) v.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    };
    for (const auto& [name, data] : parts) {
        std::uint32_t crc = 0xffffffffu;
        for (const unsigned char c : data) crc = crc_table[(crc ^ c) & 0xff] ^ (crc >> 8);
        crc ^= 0xffffffffu;
        const auto offset = out.size();
        put(out, 0x04034b50, 4); put(out, 20, 2); put(out, 0, 2); put(out, 0, 2); put(out, 0, 2); put(out, 0x21, 2);
        put(out, crc, 4); put(out, data.size(), 4); put(out, data.size(), 4); put(out, name.size(), 2); put(out, 0, 2);
        out.insert(out.end(), name.begin(), name.end());
        out.insert(out.end(), data.begin(), data.end());
        put(directory, 0x02014b50, 4); put(directory, 20, 2); put(directory, 20, 2); put(directory, 0, 2);
        put(directory, 0, 2); put(directory, 0, 2); put(directory, 0x21, 2); put(directory, crc, 4);
        put(directory, data.size(), 4); put(directory, data.size(), 4); put(directory, name.size(), 2);
        put(directory, 0, 2); put(directory, 0, 2); put(directory, 0, 2); put(directory, 0, 2);
        put(directory, 0, 4); put(directory, offset, 4);
        directory.insert(directory.end(), name.begin(), name.end());
    }
    const auto start = out.size();
    out.insert(out.end(), directory.begin(), directory.end());
    put(out, 0x06054b50, 4); put(out, 0, 2); put(out, 0, 2); put(out, parts.size(), 2); put(out, parts.size(), 2);
    put(out, directory.size(), 4); put(out, start, 4); put(out, 0, 2);
    return out;
}

constexpr const char* word = "http://schemas.openxmlformats.org/wordprocessingml/2006/main";

// Minimal package; a numbered paragraph is outside the strict profile.
std::vector<std::uint8_t> package(const std::string& body) {
    return stored_zip({
        {"_rels/.rels", "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
                        "<Relationship Id=\"main\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/></Relationships>"},
        {"[Content_Types].xml", "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
                                "<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/></Types>"},
        {"word/document.xml", std::string("<w:document xmlns:w=\"") + word + "\"><w:body>" + body + "</w:body></w:document>"},
    });
}

// Synthetic content through the public editing API only. The trailing paragraph
// keeps the body from ending in a table, which Word-style packages normalize.
std::shared_ptr<Document> sample_document() {
    auto document = std::make_shared<Document>();
    document->edit("Sample", [](Edit& edit) {
        edit.insert({1, 0}, "Caf\xC3\xA9 \xE4\xB8\x96\xE7\x95\x8C");
        CharacterFormatPatch bold;
        bold.bold = true;
        edit.format_characters(1, 0, 5, bold); // "Café" is five UTF-8 bytes.
        const auto table = edit.insert_table(body_story, 1, 2, 2);
        const auto cells = find_table(edit.state(), table).cells;
        edit.insert({find_story(edit.state(), cells.front()).blocks.front().id, 0}, "Cell");
        edit.append_paragraph("After");
    });
    return document;
}

// Compare in reading order, so registry order and identities do not matter.
std::string flatten(const DocumentState& state, StoryId story) {
    std::string text;
    for (const auto& block : find_story(state, story).blocks) {
        if (block.kind == BlockKind::paragraph) {
            text += find_paragraph(state, block.id).text + "|";
            continue;
        }
        text += "[";
        for (const auto cell : find_table(state, block.id).cells) text += flatten(state, cell) + ";";
        text += "]";
    }
    return text;
}

std::string body_text(const Document& document) {
    return flatten(*document.snapshot(), body_story);
}

void write_open_roundtrip(const fs::path& folder) {
    const auto source = sample_document();
    const auto file = folder / "sample.docx";
    const auto saved = save_docx(*source, file, [](const auto&) { return false; });
    require(saved.has_value(), "Strict save was refused");
    require(fs::exists(file) && !fs::exists(folder / "sample.docx.typelior-tmp"), "Save left a temporary file");

    Document live;
    live.edit("Working", [](Edit& edit) { edit.insert({1, 0}, "Working draft"); edit.append_paragraph("Second"); });
    auto selection = live.track({{{2, 3}}, {{2, 3}}});
    const auto opened = open_docx(live, file, [](const auto&) { return false; });
    require(opened.has_value(), "Strict open was refused");
    require(body_text(live) == body_text(*source), "Opened text differs from the saved document");
    require(live.snapshot()->tables.size() == 1, "Table was lost");
    require(live.undo_label() == "Open DOCX", "Open is not one history entry");
    require(live.undo(), "Open is not undoable");
    require(body_text(live) == "Working draft|Second|", "Undo restored the wrong text");
    require(selection.value().first.position.paragraph == 2 && selection.value().first.position.byte_offset == 3,
            "Undo lost the selection");
    live.redo();
    require(body_text(live) == body_text(*source), "Redo lost the opened document");

    // The opened state must survive the recovery codec, including its ID frontier.
    const auto encoded = encode_checkpoint(live.checkpoint());
    const auto decoded = decode_checkpoint(encoded);
    Document restored(decoded);
    require(body_text(restored) == body_text(live) && decoded.next_id == live.checkpoint().next_id,
            "Recovery codec changed the opened document");
}

void unsupported_policy(const fs::path& folder) {
    const auto numbered = folder / "numbered.docx";
    const auto bytes = package("<w:p><w:pPr><w:numPr/></w:pPr><w:r><w:t>Item</w:t></w:r></w:p>");
    write_text(numbered, std::string(bytes.begin(), bytes.end()));

    Document live;
    live.edit("Working", [](Edit& edit) { edit.insert({1, 0}, "Keep me"); });
    const auto before = live.snapshot();
    std::size_t asked = 0;
    const auto declined = open_docx(live, numbered, [&](const std::vector<DocxIssue>& issues) {
        ++asked;
        require(!describe_issues(issues, DocxIssueKind::unsupported).empty(), "Report has no unsupported lines");
        return false;
    });
    require(asked == 1 && !declined && live.snapshot() == before && live.undo_label() == "Working",
            "A declined open changed the document or history");
    const auto accepted = open_docx(live, numbered, [](const auto&) { return true; });
    require(accepted && !accepted->empty() && body_text(live) == "Item|", "Approved omissions were not applied");

    Document unsupported;
    unsupported.edit("Field", [](Edit& edit) { edit.add_field(FieldKind::page, {{1, 0}}); });
    const auto target = folder / "field.docx";
    const auto refused = save_docx(unsupported, target, [](const auto&) { return false; });
    require(!refused && !fs::exists(target), "A declined save wrote a file");
    const auto forced = save_docx(unsupported, target, [](const auto&) { return true; });
    require(forced && fs::exists(target), "An approved save did not write the file");

    // Approval may run nested host callbacks. A stale snapshot must never replace
    // the destination or be reported by the host as the current saved revision.
    const auto saved_bytes = read_text(target);
    rejects<RevisionConflict>([&] {
        save_docx(unsupported, target, [&](const auto&) {
            unsupported.edit("Typing during approval", [](Edit& edit) { edit.insert({1, 0}, "Newer text"); });
            return true;
        });
    }, "Save accepted a changed document after modal approval");
    require(read_text(target) == saved_bytes, "Stale save replaced the existing destination");
    require(body_text(unsupported) == "Newer text|", "Save conflict lost the newer edit");
}

void failures_leave_things_intact(const fs::path& folder) {
    Document live;
    live.edit("Working", [](Edit& edit) { edit.insert({1, 0}, "Keep me"); });
    const auto before = live.snapshot();
    const auto garbage = folder / "garbage.docx";
    write_text(garbage, "This is not a ZIP package");
    rejects<std::invalid_argument>([&] { open_docx(live, garbage, [](const auto&) { return true; }); },
                                   "Garbage was accepted");
    rejects<std::runtime_error>([&] { open_docx(live, folder / "missing.docx", [](const auto&) { return true; }); },
                                "A missing file was accepted");
    rejects<std::runtime_error>([&] {
        open_docx(live, folder / "sample.docx", [](const auto&) { return true; },
                  [](const Snapshot&) { throw std::runtime_error("No font resources"); });
    }, "A failing prepare hook did not abort the open");
    require(live.snapshot() == before && live.undo_label() == "Working", "A failed open changed the document");

    const auto oversized = folder / "oversized.docx";
    { std::ofstream(oversized, std::ios::binary) << 'x'; }
    fs::resize_file(oversized, 64ull * 1024 * 1024 + 1);
    rejects<std::runtime_error>([&] { read_docx_file(oversized); }, "An oversized file was read");
    fs::remove(oversized);

    // A blocked temporary path makes the write fail before the destination is touched.
    const auto destination = folder / "existing.docx";
    write_text(destination, "previous content");
    fs::create_directory(folder / "existing.docx.typelior-tmp");
    const auto document = sample_document();
    rejects<std::runtime_error>([&] { save_docx(*document, destination, [](const auto&) { return false; }); },
                                "A blocked write succeeded");
    require(read_text(destination) == "previous content", "A failed save damaged the destination");
    fs::remove(folder / "existing.docx.typelior-tmp");

    save_docx(*document, destination, [](const auto&) { return false; });
    require(read_text(destination).substr(0, 2) == "PK" && !fs::exists(folder / "existing.docx.typelior-tmp"),
            "Save did not replace the existing file atomically");
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::invalid_argument("Usage: typelior-docx-workflow OUTPUT_DIR");
        const fs::path folder = fs::path(argv[1]);
        fs::remove_all(folder);
        fs::create_directories(folder);
        write_open_roundtrip(folder);
        unsupported_policy(folder);
        failures_leave_things_intact(folder);
        std::cout << "PASS DOCX open/save workflow: undo, recovery codec, omissions, atomic save and failures\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
