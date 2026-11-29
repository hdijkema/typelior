# Phase 4.1 progress - initial editor and Typelior application

Updated 2026-11-29. Basic editing/recovery and the first application shell are
implemented. Step 4.1 remains **in progress** because platform input qualification
and navigation refinements are still open. The [roadmap](../../fltk-writer/roadmap.md)
contains the shared checkboxes and current position.

## Delivered

- Headless TextEditor over canonical transactions: tracked selections, UTF-8/
  grapheme deletion, multi-paragraph replacement, hard/soft breaks and typing groups.
- Native FLTK keyboard/composition adapter, plain clipboard, caret/reveal and basic
  navigation, with current-revision hit geometry and stale composition rejection.
- One central Typelior page view, native menus/reused toolbar, whole-paragraph
  bold/italic/point-size/alignment, zoom/status and actual shared extra windows.
- Office light/dark fltk-css presentation and copied host-translated labels without
  changing authored layout. Complete catalogs are not bundled.
- Validated checkpoint/frontier import plus background versioned SQLite recovery:
  coherent commits, recent history, explicit corrupt-head fallback and stale writer
  protection. Normal startup restores one local working document or starts empty.

## Automated evidence

Windows x64, MSVC 19.44 Release, 2026-11-29:

| Configuration | Result |
| --- | --- |
| Component contracts/example | 3/3 |
| Installed native viewport/input/screen-PDF | 3/3 |
| Canonical layout/output/independent PDF | 5/5 |
| Typelior source Release | 8/8 |
| Typelior installed writer package | 8/8 |
| Core-only consumer from full SDK with optional discovery disabled | 1/1 |

The recovery executable verifies a complete graph roundtrip, latest coalesced
revision, retained-row count, IO/foreign-file failures, corrupt-head fallback and
stale writer rejection. A separate test starts the actual application twice with
an isolated path. Between runs a SQLite writer exits abruptly before COMMIT;
its partial row remains invisible and the next application restores/extends the
complete saved revision. No default user recovery, ZC4 data, keys or system
clipboard is used in tests. The native application screenshot was visually inspected.

## Remaining qualification

Real Windows IME/dead-key candidate UI, cancellation/CJK fallback coverage,
external system clipboard, visual-bidi/word navigation and queued vertical keys
while layout is pending remain open. Tests qualify the FLTK adapter, not those
OS interactions. Disk-full/power-loss hardware fault injection, other platforms,
clean-machine packaging, mixed character runs and DOCX/save-as remain later work.

Current architecture: [editing](../../fltk-writer/docs/EDITING.md) and
[host recovery](RECOVERY.md). The standalone engine repository is the next structural
step; the current package targets remain the pre-extraction baseline until that
migration is tested. No Word parity or representative performance claim is made.
