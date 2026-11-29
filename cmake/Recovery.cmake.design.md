# Explicit SQLite/recovery build

Resolve TYPELIOR_SQLITE_SOURCE from workspace/shared dependency hints without
replacing an explicit cache override. Verify sqlite3.c/h SHA256 against the pinned
upstream source manifest; no normal configure downloads source. Build unchanged
SQLite as a static library, thread-safe with dynamic extension loading omitted.

Build the host-only checkpoint/recovery target over public writer core. The engine
acquires no database or GUI dependency. This module is reused by standalone recovery
tests and the application; callers enable the C compiler. Source manifest documents
release URL/archive SHA3 and file hashes. No existing Anathrion SQLite/codec is used.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
