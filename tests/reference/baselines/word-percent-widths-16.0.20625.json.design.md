# word-percent-widths-16.0.20625.json

Eleven synthetic mode-15 captures from tests/layout/percent_widths.cpp. Captured
through the existing bounded fresh-Word runner, read-only inputs, new DOCX/PDF
outputs and source-hash preservation. Each entry records the exact input/output
hashes, grid widths and PDF Alpha/Beta origins in twips. Known deltas compare Word
against the native formula, including the remaining outer-border width/position
differences. This is measured evidence, not a desired-values specification.

The offline verifier fails on input drift or changed native geometry. Regenerate
only after a deliberate reference campaign and review the deltas. Raw packages,
PDFs, owned-process identity and complete manifest remain in the ignored capture
folder recorded in QUALITY. No arbitrary-file, pagination or OS-input claim.
