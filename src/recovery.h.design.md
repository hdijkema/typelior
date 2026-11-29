# Application-owned automatic recovery API

read_recovery opens an explicit SQLite path read-only and returns the newest valid
complete checkpoint. Missing files return null. Foreign schema/version or no valid
payload throws. A fallback reports the number of rejected newer records and the
actual head sequence so the host can notify the user and resume safely.

RecoveryStore shares one Document. Lifecycle, flush/retain/status calls belong to
the owner thread. Its observer captures Document::checkpoint; a private worker
owns serialization and SQLite. There is one coalesced pending value, not a queue
per keystroke. Saved revision is exposed only after COMMIT. flush waits for its
captured request serial (including retention requests), or throws on timeout/error.

expected_sequence comes from loading that file (zero only for a new empty store).
A sequence mismatch rejects stale concurrent writers. retain keeps 1..1000 recent
complete records after a newer commit. Destruction disconnects, drains and joins;
explicit flush is needed to surface final failures before closing a UI. Storage is
local plaintext SQLite. Encryption/clinical compatibility belongs to the host app.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
