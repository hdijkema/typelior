# Resolved rotated row-frame and DOCX regression

The headless executable owns seven synthetic snapshots with pinned font input:
short/long text, explicit LF, multiple paragraphs, clockwise/counterclockwise,
a nested owning table and a narrow rotated cell next to a 20-line peer. Exact
15 pt line spacing makes physical column widths independently countable. The
horizontal peer fixes row height; each rotated line must use the full final
inline and cross-axis frame. Content-fit widths must equal actual column heights
plus margins, and remaining overflow must be absent. The tall case specifically
catches stale provisional overflow reports that the larger peer frame resolves.

Every fixture exports through the production DOCX writer, reimports strictly and
requires identical line count, rotation frames and baselines. The nested parent
contains its required final Word paragraph explicitly: automatic insertion of a
minimal cell tail is a separately reported normalization and is not this test's
preservation claim. The first old-engine run fails the final-peer-height assertion.

The producer writes native PDF, engine DOCX and cases.json beneath the explicit
artifact directory. Optional offline verification compares source hashes and
rotated text columns to a retained Word baseline. Live capture is a separate,
serial developer operation against immutable copies; it must not overlap a test
that rewrites its inputs. No user files, GUI, clipboard or recovery store enter
this test. Full Word geometry and standalone rotated auto-height remain open.

## Compact Word auto-row control (SDK 0.22.2)

A third explicit CLI argument supplies the owned rotated-auto-short.docx, whose
bytes were previously captured in Word. The test imports those exact bytes,
requires a 300-twip rotated inline span, five columns, a 516-twip margin-inclusive
row and no issues, then emits native PDF and a byte-identical input copy for the
offline source-hash oracle. Production export/reopen must retain frames/baselines.
Variants require counterclockwise compact behavior, unchanged 1600-twip minimum/
exact rows and a 2400-twip long-text fallback rather than clipping. The original
seven-case producer/Word baseline remains separate and unchanged.

The producer manifest now includes the compact input as its eighth case for
future optional captures; the normal offline baseline still separates seven
peer records from compact metadata.
