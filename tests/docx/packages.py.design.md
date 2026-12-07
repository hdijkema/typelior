# packages.py

## Responsibility

Independent Python ZIP/XML checks around the C++ DOCX operations, plus the shared `run` helper used by other DOCX test scripts.

## Structure and internal flow

`qualify` runs the native roundtrip, then verifies the generated package with Python's zipfile and ElementTree: tables, spans, headers, bookmark and nested text. It builds a hand-written package with unrelated part names and namespace prefixes to catch filename/prefix assumptions, converts it, and checks text, tab and break output. A table of hostile or unsupported inputs asserts the exact exit code and report code: non-ZIP, traversal, duplicate case-folded names, macro part, DOCTYPE, numbering, drawing and floating table. Normalizations that keep the visible result must import strictly with an INFO notice: a theme-relative color and an autofit table. `qualify_character_styles` builds a package with a styles part (a character style based on another) and checks that the exported run carries the flattened bold, italic and color while a plain run stays untouched, and that a cyclic `basedOn` chain is rejected. Lossy opt-in must still report omissions.

## API, ownership and failure behavior

Arguments: executable and a private output folder. Assertion or subprocess mismatch fails with captured output. Uses only the standard library; no network, Word or user data.

## Relationships and qualification

Complements contracts.cpp and mutations.py. These are profile-boundary checks, not XSD validation or full Word compatibility.
