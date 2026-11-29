# Canonical checkpoint/SQLite behavior scenarios

Create a synthetic graph including table cells, linked frames, bookmark/field,
soft LF, style and tab values. Encode/decode/re-encode equality verifies all current
fields. RecoveryStore is then exercised against unique explicit build-tree paths:
coalesced writes/flush, saved revision, independent reopen, stale writer rejection,
retention requests, uncommitted transaction rollback, corrupt-head fallback and
resuming after fallback. Foreign schema and truncated payloads reject.

No application data is used. This test closes an uncommitted connection; the actual
abrupt-process interruption and application restart are separately exercised by
application.py. OS disk-full/power-loss tests and encrypted persistence remain open.
