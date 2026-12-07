# packages.py

## Responsibility

Independent Python ZIP/XML checks around the C++ DOCX operations, plus the shared `run` helper used by other DOCX test scripts.

## Structure and internal flow

`qualify` runs the native roundtrip, then verifies the generated package with Python's zipfile and ElementTree: tables, spans, headers, bookmark and nested text. It builds a hand-written package with unrelated part names and namespace prefixes to catch filename/prefix assumptions, converts it, and checks text, tab and break output. A table of hostile or unsupported inputs asserts the exact exit code and report code: non-ZIP, traversal, duplicate case-folded names, macro part, DOCTYPE, numbering, drawing and floating table. Lossy opt-in must still report the omission.

## API, ownership and failure behavior

Arguments: executable and a private output folder. Assertion or subprocess mismatch fails with captured output. Uses only the standard library; no network, Word or user data.

## Relationships and qualification

Complements contracts.cpp and mutations.py. These are profile-boundary checks, not XSD validation or full Word compatibility.
