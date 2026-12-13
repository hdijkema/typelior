# SQLite publication worker and read validation

Database/Statement/Transaction are concrete RAII owners. A connection is confined
to its worker or read scope. All payloads are bound parameters. Initialization
checks application_id 0x5459504c and user_version 1, rejecting a foreign nonempty
SQLite database; a new identity/schema is created atomically. The qualified SQLite
3.54.1 source is unchanged. WAL plus synchronous FULL provide transaction durability
under SQLite's documented OS/storage assumptions.

save encodes one immutable checkpoint, computes its corruption checksum, begins
an immediate transaction and compares the actual head sequence with the loaded
expected head. Insert and COMMIT publish the complete record together. prune is a
separate later transaction: cleanup failure cannot invalidate the new checkpoint.

Data coalesces checkpoint captures under a mutex and performs IO without holding
that mutex. requested/completed serials make flush wait even when the revision is
unchanged but retention was requested. saved/error status is synchronized. Shutdown
drains the pending slot and joins before mutex/document state disappears. Errors
remain visible; a failed stale writer does not resume automatically over newer data.

read_recovery validates checksum and the whole decoded graph, falling back only to
older valid records and reporting that explicitly. Tests cover independent reopen,
interrupted transactions, stale processes, corruption fallback and foreign files.
Actual application restart also runs in an isolated subprocess test. Hardware power
loss, disk-full/fault injection, encryption and release migration remain unqualified.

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
