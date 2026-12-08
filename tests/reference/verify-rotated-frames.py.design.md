# Offline rotated Word column oracle

columns composes the PDF text and current transforms to identify quarter-turn
baselines in actual PDFs. It preserves content-stream column order and records
searchable normalized text, physical origins and actual subset font names.

Default verify reads the source-hashed seven-case Word baseline and current native
PDFs. It requires identical observed Word column text/breaks, retained native font
names and unchanged explicitly recorded Word/native origin deltas. Metric/border
differences are kept as limitations, not hidden behind a visual parity score.

The optional --capture mode accepts only a complete owned run-word-capture output,
checks its input/PDF hashes and matching native columns, and exclusively creates
new baseline metadata. It never starts Word, edits documents, rewrites an existing
baseline or changes user settings. Live Word startup remains in the existing
bounded process-identity runner. Font names alone do not prove exact font bytes.

CTest uses a fixture dependency after the native PDF/DOCX producer; live captures
must use finished immutable inputs outside that actively regenerated directory.
