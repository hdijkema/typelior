// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace typelior_test {
// A stored (uncompressed) ZIP lets the test author exact XML without an archive library.
inline std::vector<std::uint8_t> stored_zip(const std::map<std::string, std::string>& parts) {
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

inline constexpr const char* word = "http://schemas.openxmlformats.org/wordprocessingml/2006/main";

// Minimal package; a numbered paragraph is outside the strict profile.
inline std::vector<std::uint8_t> package(const std::string& body, const std::string& family = {}) {
    std::map<std::string,std::string> parts{
        {"_rels/.rels", "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
                        "<Relationship Id=\"main\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/></Relationships>"},
        {"[Content_Types].xml", "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
                                "<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/></Types>"},
        {"word/document.xml", std::string("<w:document xmlns:w=\"") + word + "\"><w:body>" + body + "</w:body></w:document>"},
    };
    if(!family.empty()) {
        parts["word/_rels/document.xml.rels"]="<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"styles\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/></Relationships>";
        parts["word/styles.xml"]=std::string("<w:styles xmlns:w=\"")+word+"\"><w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii=\""+family+"\" w:hAnsi=\""+family+"\"/></w:rPr></w:rPrDefault></w:docDefaults></w:styles>";
    }
    return stored_zip(parts);
}

} // namespace typelior_test
