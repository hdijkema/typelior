# verify-percent-widths.py

Offline independent ZIP/XML, Poppler PDF and retained Word baseline verifier.
The one argument is the generated percent-width fixture directory. It checks all
eleven deterministic input hashes, explicit compatibilityMode 15, integral grid
widths and PDF word origins against native geometry. Retained Word grid/text
measurements use exact documented deltas, preserving known outer-border gaps
rather than accepting an arbitrary visual tolerance. No Word process is started.

Python stdlib plus the explicitly provisioned pdftotext executable are test-only
dependencies. subprocess calls are bounded; malformed/missing artifacts or changed
reference inputs fail the test. The baseline records Word version and input,
resaved-package and PDF hashes; these are synthetic captures, not user files.
