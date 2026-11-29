// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "checkpoint_codec.h"
#include <filesystem>
#include <optional>

namespace typelior {
struct RecoveredDocument {
    fltk_writer::DocumentCheckpoint checkpoint;
    std::int64_t sequence;
    std::int64_t head_sequence;
    std::size_t rejected_newer = 0;
};
// Missing file returns null. Existing foreign/unsupported/corrupt files reject;
// a corrupt latest payload may recover an older validated checkpoint explicitly.
std::optional<RecoveredDocument> read_recovery(const std::filesystem::path& path);

// goal: Publish coherent background SQLite checkpoints for one host document.
// pre: Owner-thread lifecycle/queries; explicit host path and loaded head sequence.
// result: One coalesced pending checkpoint, durable transaction publication and
//         bounded retained history; concurrent stale writers fail without overwrite.
// internals: Worker owns SQLite/serialization; callbacks capture one immutable
//            checkpoint. Destruction drains/joins. Errors remain observable.
class RecoveryStore {
public:
    RecoveryStore(std::filesystem::path path, std::shared_ptr<fltk_writer::Document> document,
                  std::int64_t expected_sequence = 0, std::size_t keep = 8);
    ~RecoveryStore();
    RecoveryStore(const RecoveryStore&) = delete;
    RecoveryStore& operator=(const RecoveryStore&) = delete;
    void flush(); // Explicit close boundary; throws on failure, leaves last durable data.
    void retain(std::size_t count); // 1..1000; cleanup follows a new committed checkpoint.
    std::optional<std::uint64_t> saved_revision() const;
    std::string error() const;
private:
    struct Data;
    std::unique_ptr<Data> data_;
    fltk_writer::Connection connection_;
};
} // namespace typelior
