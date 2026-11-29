# Actual executable restart/interruption proof

Run the built application in test-only --recovery-smoke mode twice against a unique
explicit temporary SQLite file. No default LOCALAPPDATA path is read. Independent
Python SQLite reads verify revision and exact UTF-8 payload after each process exits.
Between runs, a separate writer process begins a real transaction and exits abruptly
with os._exit(73) before commit. Its partial insert must not become visible; the
second application process must restore and extend the complete previous revision.

Contextlib.closing explicitly closes Python SQLite handles (its transaction context
alone does not close Windows file handles). Temporary paths are resolved/checked
inside the explicit test artifact directory before automatic cleanup. No shell,
Word, native clipboard or user recovery file is used. This proves process-level
transaction rollback/reopen, not hardware power-loss or disk-error guarantees.
