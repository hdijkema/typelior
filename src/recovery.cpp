// SPDX-License-Identifier: LGPL-3.0-or-later
#include "recovery.h"
#include <sqlite3.h>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <chrono>
#include <algorithm>

namespace typelior {
namespace {
struct Database {
    sqlite3* db = nullptr;
    // Each connection belongs to one worker/read scope; SQLite handles OS locking.
    Database(const std::filesystem::path& path, bool write) {
        const auto utf8 = path.u8string();
        const auto flags = write ? SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE : SQLITE_OPEN_READONLY;
        if (sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()), &db, flags | SQLITE_OPEN_NOMUTEX, nullptr) != SQLITE_OK) {
            const std::string error = db ? sqlite3_errmsg(db) : "Cannot allocate SQLite connection";
            if (db) sqlite3_close(db); db = nullptr;
            throw std::runtime_error(error);
        }
        sqlite3_busy_timeout(db, 3000);
        sqlite3_limit(db, SQLITE_LIMIT_LENGTH, 65 * 1024 * 1024);
    }
    ~Database() { if (db) sqlite3_close(db); }
    void execute(const char* sql) {
        if (sqlite3_exec(db, sql, nullptr, nullptr, nullptr) != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }
};
struct Statement {
    sqlite3* db;
    sqlite3_stmt* statement = nullptr;
    Statement(Database& database, const char* sql) : db(database.db) {
        if (sqlite3_prepare_v2(db, sql, -1, &statement, nullptr) != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }
    ~Statement() { sqlite3_finalize(statement); }
    bool row() {
        const auto code = sqlite3_step(statement);
        if (code == SQLITE_ROW) return true;
        if (code == SQLITE_DONE) return false;
        throw std::runtime_error(sqlite3_errmsg(db));
    }
};
struct Transaction {
    Database& database;
    bool committed = false;
    explicit Transaction(Database& db) : database(db) { db.execute("BEGIN IMMEDIATE"); }
    ~Transaction() { if (!committed) sqlite3_exec(database.db, "ROLLBACK", nullptr, nullptr, nullptr); }
    void commit() { database.execute("COMMIT"); committed = true; }
};
std::int64_t scalar(Database& database, const char* sql) {
    Statement value(database, sql);
    if (!value.row()) throw std::runtime_error("Missing recovery metadata");
    return sqlite3_column_int64(value.statement, 0);
}
constexpr int application_id = 0x5459504c;

// Do not adopt a foreign SQLite database. Creation/identity/schema are atomic.
void initialize(Database& database) {
    Transaction transaction(database);
    const auto id = scalar(database, "PRAGMA application_id");
    const auto tables = scalar(database, "SELECT count(*) FROM sqlite_schema WHERE type='table' AND name NOT LIKE 'sqlite_%'");
    if (id == 0 && tables == 0) {
        database.execute("PRAGMA application_id=1415139404; PRAGMA user_version=1;"
            "CREATE TABLE checkpoints(sequence INTEGER PRIMARY KEY AUTOINCREMENT, revision TEXT NOT NULL,"
            "payload BLOB NOT NULL, checksum TEXT NOT NULL, created_utc TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)");
    } else if (id != application_id || scalar(database, "PRAGMA user_version") != 1)
        throw std::runtime_error("File is not a supported Typelior recovery database");
    transaction.commit();
    database.execute("PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL");
}

// Sequence CAS and payload publish share one transaction. Older workers/processes
// cannot silently replace a checkpoint based on a different recovered head.
std::int64_t save(Database& database, const turjan::DocumentCheckpoint& checkpoint, std::int64_t expected) {
    const auto bytes = encode_checkpoint(checkpoint);
    const auto checksum = checkpoint_checksum(bytes);
    Transaction transaction(database);
    if (scalar(database, "SELECT coalesce(max(sequence),0) FROM checkpoints") != expected)
        throw std::runtime_error("Recovery changed in another process; checkpoint was not overwritten");
    Statement insert(database, "INSERT INTO checkpoints(revision,payload,checksum) VALUES(?1,?2,?3)");
    const auto revision = std::to_string(checkpoint.state->revision);
    if (sqlite3_bind_text(insert.statement, 1, revision.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
        sqlite3_bind_blob(insert.statement, 2, bytes.data(), static_cast<int>(bytes.size()), SQLITE_TRANSIENT) != SQLITE_OK ||
        sqlite3_bind_text(insert.statement, 3, checksum.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK)
        throw std::runtime_error("Cannot bind recovery payload");
    (void)insert.row();
    const auto sequence = sqlite3_last_insert_rowid(database.db);
    transaction.commit();
    return sequence;
}

// History cleanup is a separate transaction, after the new checkpoint is durable.
void prune(Database& database, std::size_t keep) {
    Transaction transaction(database);
    Statement remove(database, "DELETE FROM checkpoints WHERE sequence NOT IN (SELECT sequence FROM checkpoints ORDER BY sequence DESC LIMIT ?1)");
    sqlite3_bind_int64(remove.statement, 1, static_cast<sqlite3_int64>(keep));
    (void)remove.row(); transaction.commit();
}
}

// Read-only loading returns the newest entirely validated payload, explicitly
// reporting skipped damaged newer records without adopting a foreign database.
std::optional<RecoveredDocument> read_recovery(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) return {};
    Database database(path, false);
    if (scalar(database, "PRAGMA application_id") != application_id || scalar(database, "PRAGMA user_version") != 1)
        throw std::runtime_error("File is not a supported Typelior recovery database");
    Statement rows(database, "SELECT sequence,payload,checksum FROM checkpoints ORDER BY sequence DESC");
    std::size_t rejected = 0;
    std::int64_t head = 0;
    while (rows.row()) {
        const auto sequence = sqlite3_column_int64(rows.statement, 0);
        if (!head) head = sequence;
        try {
            const auto* data = static_cast<const unsigned char*>(sqlite3_column_blob(rows.statement, 1));
            const auto size = sqlite3_column_bytes(rows.statement, 1);
            const auto* checksum = reinterpret_cast<const char*>(sqlite3_column_text(rows.statement, 2));
            if (!data || size <= 0 || !checksum || sqlite3_column_bytes(rows.statement, 2) != 16 ||
                checkpoint_checksum({data, static_cast<std::size_t>(size)}) != std::string_view(checksum, 16))
                throw std::invalid_argument("Recovery payload checksum mismatch");
            return RecoveredDocument{decode_checkpoint({data, static_cast<std::size_t>(size)}), sequence, head, rejected};
        } catch (const std::exception&) { ++rejected; }
    }
    if (rejected) throw std::runtime_error("No valid recovery checkpoint remains");
    return {};
}

struct RecoveryStore::Data {
    std::filesystem::path path;
    std::shared_ptr<turjan::Document> document;
    mutable std::mutex mutex;
    std::condition_variable condition;
    std::optional<turjan::DocumentCheckpoint> pending;
    std::optional<std::uint64_t> saved;
    std::string failure;
    std::int64_t expected;
    std::size_t keep;
    bool shutdown = false;
    std::uint64_t requested = 0, completed = 0, expedited = 0;
    std::chrono::steady_clock::time_point queued_at,changed_at;
    std::jthread worker;

    // Capture the complete state/frontier on the owner thread, never in pieces.
    void request() {
        auto checkpoint = document->checkpoint();
        std::lock_guard lock(mutex);
        const auto now=std::chrono::steady_clock::now();
        if(!pending) queued_at=now;
        changed_at=now;pending = std::move(checkpoint); ++requested; condition.notify_all();
    }
    // Serialize on the sole writer thread; publish saved/completed only after COMMIT.
    void run() {
        try {
            if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
            Database database(path, true); initialize(database);
            for (;;) {
                std::optional<turjan::DocumentCheckpoint> checkpoint;
                std::size_t retention;
                std::uint64_t serial;
                {
                    std::unique_lock lock(mutex);
                    condition.wait(lock, [&] { return shutdown || pending.has_value(); });
                    if (!pending && shutdown) return;
                    // Bundle rapid input without starving continuous typing.
                    // Explicit flush and teardown bypass this quiet/max-age wait.
                    while(!shutdown && expedited<=completed) {
                        const auto wake=std::min(changed_at+std::chrono::milliseconds(500),queued_at+std::chrono::seconds(1));
                        if(std::chrono::steady_clock::now()>=wake) break;
                        condition.wait_until(lock,wake);
                    }
                    checkpoint = std::move(pending); pending.reset(); retention = keep; serial = requested;
                }
                expected = save(database, *checkpoint, expected);
                std::string cleanup_error;
                try { prune(database, retention); }
                catch (const std::exception& error) { cleanup_error = std::string("Checkpoint saved; history cleanup failed: ") + error.what(); }
                {
                    std::lock_guard lock(mutex);
                    saved = checkpoint->state->revision; completed = serial;
                    failure = std::move(cleanup_error);
                }
                condition.notify_all();
            }
        } catch (const std::exception& error) {
            std::lock_guard lock(mutex); failure = error.what(); condition.notify_all();
        }
    }
    ~Data() {
        { std::lock_guard lock(mutex); shutdown = true; }
        condition.notify_all(); // Last member jthread joins before shared state dies.
    }
};

// Register coherent owner-thread captures before starting the private IO worker.
RecoveryStore::RecoveryStore(std::filesystem::path path, std::shared_ptr<turjan::Document> document,
                             std::int64_t expected_sequence, std::size_t keep) : data_(std::make_unique<Data>()) {
    if (!document || path.empty() || !keep || keep > 1000 || expected_sequence < 0)
        throw std::invalid_argument("Invalid recovery session parameters");
    data_->path = std::move(path); data_->document = std::move(document); data_->expected = expected_sequence; data_->keep = keep;
    connection_ = data_->document->observe([](void* context, const turjan::Change&) noexcept {
        static_cast<Data*>(context)->request();
    }, data_.get());
    data_->request();
    data_->worker = std::jthread([data = data_.get()] { data->run(); });
}
RecoveryStore::~RecoveryStore() = default;

// Explicit flush waits for the current revision; worker errors never report success.
void RecoveryStore::flush() {
    std::unique_lock lock(data_->mutex);
    const auto serial = data_->requested;
    data_->expedited=std::max(data_->expedited,serial);data_->condition.notify_all();
    if (!data_->condition.wait_for(lock, std::chrono::seconds(10), [&] { return data_->completed >= serial || !data_->failure.empty(); }))
        throw std::runtime_error("Recovery checkpoint deadline exceeded");
    if (!data_->failure.empty()) throw std::runtime_error(data_->failure);
}
void RecoveryStore::retain(std::size_t count) {
    if (!count || count > 1000) throw std::invalid_argument("Retention must be 1..1000 checkpoints");
    { std::lock_guard lock(data_->mutex); data_->keep = count; }
    data_->request();
}
std::optional<std::uint64_t> RecoveryStore::saved_revision() const { std::lock_guard lock(data_->mutex); return data_->saved; }
std::string RecoveryStore::error() const { std::lock_guard lock(data_->mutex); return data_->failure; }
} // namespace typelior
