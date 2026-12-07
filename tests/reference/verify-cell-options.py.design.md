# Reference evidence contract

Offline verifier regenerates exact synthetic DOCX input hashes in an owned
temporary directory, reads reviewed observations and measures native counterpart
PDFs through the same independent Poppler reader. Check wrapping/compression/LF,
natural glyph widths plus expanded gaps and relative margin override. Explicitly
assert/report the fixed-width noWrap mismatch instead of counting it as parity.
No Word process, production DOCX importer or exact font/pixel identity is assumed.
