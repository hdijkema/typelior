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


## Responsive automatic recovery (2026-12-13)

Automatic captures remain coherent and coalesced in one pending slot. The worker
waits for 500 ms of quiet input or a one-second maximum pending age, then serializes
and commits outside the mutex. Continuous typing therefore cannot postpone
recovery indefinitely or generate an uninterrupted stream of full-document writes.
The bound is to the start of serialization, not to disk completion. A crash may
lose the pending interval plus in-flight storage work. Explicit flush publishes an
urgent serial and wakes the worker immediately; teardown also bypasses bundling
and drains the latest pending revision. On-disk format, retention, checksum/stale
writer guards and error reporting remain unchanged. Tests cover sustained input,
bounded transaction count, urgent flush and teardown drain using isolated paths.
