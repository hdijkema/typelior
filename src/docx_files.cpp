// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include <algorithm>
#include <fstream>
#include <map>
#include <stdexcept>
#include <utility>

namespace typelior {
namespace {
constexpr std::uint64_t maximum_bytes = 64ull * 1024 * 1024; // The engine's package limit.
}

// A size check before allocation keeps a wrong file from exhausting memory.
std::vector<std::uint8_t> read_docx_file(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream) throw std::runtime_error("Cannot open the DOCX file");
    const auto size = stream.tellg();
    if (size < 0) throw std::runtime_error("Cannot read the DOCX file");
    if (static_cast<std::uint64_t>(size) > maximum_bytes) throw std::runtime_error("The DOCX file is larger than 64 MiB");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    stream.seekg(0);
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!stream) throw std::runtime_error("Cannot read the DOCX file");
    return bytes;
}

// The temporary sibling stays on the destination volume so the rename is one step.
void write_file_atomically(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) {
    auto temporary = path;
    temporary += ".typelior-tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (stream) {
            stream.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            stream.flush();
        }
        if (!stream) {
            stream.close();
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            throw std::runtime_error("Cannot write the DOCX file");
        }
    }
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw std::runtime_error("Cannot write the DOCX file");
    }
}

// Both imports use the frontier and revision read just before them, because the
// accept dialog may have run in between.
std::optional<std::vector<turjan::DocxIssue>> open_docx(turjan::Document& document,
                                                        const std::filesystem::path& path,
                                                        const AcceptOmissions& accept,
                                                        const PrepareImport& prepare) {
    const auto bytes = read_docx_file(path);
    turjan::DocxOptions options;
    std::uint64_t revision = 0;
    const auto frontier = [&] {
        options.first_id = document.checkpoint().next_id;
        revision = document.snapshot()->revision;
    };
    turjan::DocxImportResult imported;
    frontier();
    try {
        imported = turjan::import_docx(bytes, options);
    } catch (const turjan::DocxUnsupported& unsupported) {
        if (!accept(unsupported.issues())) return std::nullopt;
        options.allow_unsupported = true;
        frontier();
        imported = turjan::import_docx(bytes, options);
    }
    if (prepare) prepare(imported.checkpoint.state);
    document.edit(revision, "Open DOCX", [&](turjan::Edit& edit) { edit.replace_document(imported.checkpoint); });
    return std::move(imported.issues);
}

std::optional<std::vector<turjan::DocxIssue>> save_docx(const turjan::Document& document,
                                                        const std::filesystem::path& path,
                                                        const AcceptOmissions& accept) {
    const auto snapshot = document.snapshot();
    turjan::DocxExportResult exported;
    try {
        exported = turjan::export_docx(snapshot);
    } catch (const turjan::DocxUnsupported& unsupported) {
        if (!accept(unsupported.issues())) return std::nullopt;
        turjan::DocxOptions options;
        options.allow_unsupported = true;
        exported = turjan::export_docx(snapshot, options);
    }
    // A modal approval can run host callbacks. Never write an old snapshot and
    // let the caller mark a newer document revision as saved.
    if (document.snapshot() != snapshot) throw turjan::RevisionConflict();
    write_file_atomically(path, exported.bytes);
    return std::move(exported.issues);
}

// Group by code so a document with hundreds of one feature stays readable.
std::string describe_issues(const std::vector<turjan::DocxIssue>& issues, turjan::DocxIssueKind kind,
    const std::function<std::string(std::string_view)>& translate) {
    constexpr std::pair<std::string_view,std::string_view> labels[]{
        {"note-format","Note numbering format"}, {"note-restart","Note numbering restart"},
        {"note-start","Note starting number"}, {"note-position","Note placement"},
        {"note-property","Additional note properties"}, {"note-position-alias","Normalized Word note placement"},
        {"note-marker","Leading note markers"}, {"note-separator","Custom note separators"},
        {"note-custom-mark","Custom note reference marks"}, {"note-part-feature","Additional note content"},
        {"note-table","Tables inside notes"}, {"note-story","Notes in secondary text"},
        {"unreferenced-note","Notes without a reference"},
        {"contextual-spacing","Spacing between paragraphs of the same style"},
        {"contextual-spacing-table-compatibility","Legacy same-style spacing in tables"},
        {"Allow same-style spacing in table cells","Legacy same-style spacing in tables"},
        {"Same-style paragraph spacing","Spacing between paragraphs of the same style"},
        {"inline-feature","Inline document elements"}, {"unsupported-property","Additional document properties"},
        {"multiple-columns","Page text columns"}, {"Multiple text columns","Page text columns"},
        {"negative-paragraph-indent","Paragraph side indents"},
        {"w:endnoteReference","Endnote references"}, {"w:hyperlink","Hyperlink targets"},
        {"w14:ligatures","OpenType ligature settings"}, {"w:headerReference","Page headers"},
        {"w:footerReference","Page footers"}, {"w:numPr","Bullets and numbering"}
    };
    auto readable=[&](std::string_view value) {
        for(const auto& [code,label]:labels) if(value==code)
            return translate ? translate(label) : std::string(label);
        return std::string(value);
    };
    struct Group { std::size_t count = 0; std::vector<std::string> details; };
    std::map<std::string, Group> groups;
    for (const auto& issue : issues) {
        if (issue.kind != kind) continue;
        auto& group = groups[issue.code];
        ++group.count;
        if (group.details.size() < 3 && !issue.detail.empty() &&
            std::find(group.details.begin(), group.details.end(), issue.detail) == group.details.end())
            group.details.push_back(issue.detail);
    }
    std::string text;
    for (const auto& [code, group] : groups) {
        const auto label=readable(code);
        text += label + " (" + std::to_string(group.count) + " x)";
        if(label!=code) text += " ["+code+"]";
        bool first=true;
        for(const auto& detail:group.details) {
            const auto description=readable(detail);
            if(description==label) continue;
            text += (first ? ": " : "; ")+description; first=false;
        }
        text += '\n';
    }
    return text;
}
} // namespace typelior
