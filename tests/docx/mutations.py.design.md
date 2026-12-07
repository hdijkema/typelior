# mutations.py

## Responsibility

Prove that the optional DOCX import/export fails safely on damaged XML. Outcomes must be success, a structured rejection (exit 1) or an unsupported-feature report (exit 3 with an UNSUPPORTED line). A crash, abnormal exit or 20-second hang fails the test.

## Structure and internal flow

The runner first has `typelior-docx-io` generate the synthetic flow and table packages, optionally adding explicit pinned corpus fixtures. A fixed-seed generator picks one seed package and one XML part and applies one mutation: altered integer attributes (including overflow, negative and non-numeric values), a removed node, a duplicated paragraph/row/cell/table, flipped bytes, truncation, swapped Word attribute values, or deeply nested tables. Odd iterations import and also export the accepted model in lossy mode; even iterations use strict import and its report path.

## API, ownership and failure behavior

Arguments: executable, a private output folder and optional `--corpus CACHE`, `--count N` (default 400) and `--seed S` (default 20261207). Passing samples are deleted; the failing sample is retained with its exit code and stderr. The fixed seed makes failures reproducible. No network, Word, fonts, display, user document or recovery store is used.

## Relationships and qualification

Uses `run` from packages.py and the same executable as the other DOCX tests. It is a regression guard, not coverage-guided fuzzing and not a security proof. A wider campaign (`--count 1200`) was run once under MSVC AddressSanitizer without findings and is recorded in QUALITY.md. Leak detection and non-Windows platforms are not covered.
