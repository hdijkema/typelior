// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/docx.h>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace typelior {
// Called with the unsupported features of a file; true continues without them.
// It may show UI, so callers must not hold document state across it.
using AcceptOmissions = std::function<bool(const std::vector<turjan::DocxIssue>&)>;
// Called with the validated imported content just before it replaces the document,
// so the host can acquire resources (fonts) the first layout needs. Throwing aborts the open.
using PrepareImport = std::function<void(const turjan::Snapshot&)>;

// goal: Read a DOCX file completely into memory within the engine's package limit.
// pre: path names a regular file; no other process is required to keep it unchanged.
// result: The file bytes. Throws runtime_error when it cannot be opened/read or
//         exceeds 64 MiB. Content is not validated here; import_docx does that.
std::vector<std::uint8_t> read_docx_file(const std::filesystem::path& path);

// goal: Replace or create a file without ever leaving a truncated destination.
// pre: The destination directory exists and is writable.
// post: On failure the previous destination is untouched and the temporary
//       sibling is removed. Success is one rename over the destination.
// result: Throws runtime_error when writing or renaming fails.
// internals: Writes "<name>.typelior-tmp", flushes, then std::filesystem::rename,
//            which replaces an existing file on Windows and POSIX. No fsync is issued.
void write_file_atomically(const std::filesystem::path& path, std::span<const std::uint8_t> bytes);

// goal: Open a DOCX file into the live document as one undoable edit.
// pre: Call on the document's owner thread; accept may run a modal dialog.
// post: A declined, failed or invalid import leaves document and history unchanged.
//       Undo restores the previous document exactly; the file is never modified.
// result: nullopt when the user declined the omissions, otherwise the full coverage
//         report (omissions and information notices). Malformed files throw
//         invalid_argument; unreadable files throw runtime_error.
// internals: read_docx_file, then a strict import_docx with first_id at the ID
//            frontier. DocxUnsupported asks accept and, if approved, imports again
//            with allow_unsupported. prepare sees the imported snapshot, then
//            replace_document runs under the revision seen before that import, so
//            a concurrent change rejects instead of mixing.
std::optional<std::vector<turjan::DocxIssue>> open_docx(turjan::Document& document,
                                                        const std::filesystem::path& path,
                                                        const AcceptOmissions& accept,
                                                        const PrepareImport& prepare = {});

// goal: Save the current content as a DOCX file.
// pre: Owner thread; accept may run a modal dialog.
// post: The document is unchanged. The destination changes only when a complete
//       package was written (write_file_atomically).
// result: nullopt when the user declined the omissions, otherwise the coverage
//         report. Throws runtime_error when the file cannot be written, or
//         RevisionConflict if modal approval changed the exported document.
// internals: One immutable snapshot is exported strictly; DocxUnsupported asks
//            accept and, if approved, exports the same snapshot with omissions.
std::optional<std::vector<turjan::DocxIssue>> save_docx(const turjan::Document& document,
                                                        const std::filesystem::path& path,
                                                        const AcceptOmissions& accept);

// goal: Summarize issues of one kind for a user-facing report.
// result: One line per code with readable labels, retained technical codes and at
//         most three distinct details. Empty when the kind does not occur.
// internals: Known codes/XML tags map to English message IDs; an optional borrowed
//            translator localizes them synchronously. Unknown codes/details survive.
//            No source/file changes; translator failures propagate to the caller.
std::string describe_issues(const std::vector<turjan::DocxIssue>& issues, turjan::DocxIssueKind kind,
    const std::function<std::string(std::string_view)>& translate = {});
} // namespace typelior
