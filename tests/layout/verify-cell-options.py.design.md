# Independent PDF test

pypdf extracts the owned cell-options.pdf. Normalize extractor whitespace and
require the complete wrapped/fitted UTF-8 source twice, all three visible source
prefixes and the explicit short line. No-wrap deliberately clips ink; Cairo may
omit glyphs wholly outside its clip from PDF text, so full hidden no-wrap text is
asserted in the canonical model instead of falsely promised in extracted PDF.
No engine internals or live Word process is involved.

## Word policy / architecture report increment (2026-12-07)

Expanded glyph gaps can be extracted as spaces by PDF readers, including Word output. Normalize that whitespace for the short-line source check; clipped no-wrap output is still not promised to expose hidden source.
