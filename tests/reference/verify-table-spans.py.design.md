# verify-table-spans.py

Compare independent engine PDF/geometry with an isolated Word capture or a reviewed
offline baseline. Regenerate/hash the synthetic input, verify Word-resaved grid/
vertical continuation and unique ownership, and compare retained labels and merged
physical width. Recording requires a real Word manifest and an explicit destination;
offline verification never launches Word. Existing bounded run-word-capture.py owns
automation and process cleanup. This proof covers one merged case, not full pixel,
row-height, pagination or general DOCX roundtrip parity.
