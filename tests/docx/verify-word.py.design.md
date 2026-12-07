# verify-word.py

## Responsibility

Offline check of retained synthetic Word captures. It never starts Word and never reads user documents.

## Structure and internal flow

Reads the capture manifest, requires a complete run with DOCX saving, and requires exactly the two generated cases. For each case it verifies the input and Word-resaved SHA-256 values, then asks `typelior-docx-io compare` to strictly import both and compare semantics.

## API, ownership and failure behavior

Arguments: executable, generated input folder and capture folder. Hash, manifest or comparison mismatch fails. The Word version/build in the manifest is only reported.

## Relationships and qualification

Capture itself is performed explicitly by tests/reference/run-word-capture.py. This script checks semantic interchange after Word open/save, not pagination, pixel fidelity, XSD validity or every Word feature.
