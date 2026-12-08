# Offline rotated Word column oracle

columns composes the PDF text and current transforms to identify quarter-turn
baselines in actual PDFs. It preserves content-stream column order and records
searchable normalized text, physical origins and actual subset font names.

Default verify reads the source-hashed seven-peer-plus-compact Word baseline
and current native PDFs. It requires identical observed Word column text/breaks, retained native font
names and unchanged explicitly recorded Word/native origin deltas. Metric/border
differences are kept as limitations, not hidden behind a visual parity score.

The optional --capture mode accepts only a complete owned run-word-capture output,
checks its input/PDF hashes and matching native columns, and exclusively creates
new baseline metadata. It never starts Word, edits documents, rewrites an existing
baseline or changes user settings. Live Word startup remains in the existing
bounded process-identity runner. Font names alone do not prove exact font bytes.

CTest uses a fixture dependency after the native PDF/DOCX producer; live captures
must use finished immutable inputs outside that actively regenerated directory.

The compact_auto_control metadata describes an eighth owned input,
previously captured in Word. Verification requires its emitted input bytes to
match the retained source SHA-256 and its native PDF's five columns to match the
observed Word columns. Full row-border/origin equality is not asserted. Normal
verification never starts Word, downloads fixtures or reads private user inputs.

Future --capture observation requires eight complete records: seven peer controls
and compact-auto-short. It retains source/PDF hashes, per-compact capture time/Word
version, native fonts and explicit Word-minus-native metric deltas. Seven-record
captures cannot silently regenerate a baseline omitting the compact regression.
The mode was exercised offline with two retained actual capture batches of the
same Word build; no new live Word capture was performed for this increment.
