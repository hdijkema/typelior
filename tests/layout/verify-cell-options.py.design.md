# Independent PDF test

pypdf extracts the owned cell-options.pdf. Normalize extractor whitespace and
require the complete wrapped/fitted UTF-8 source twice, all three visible source
prefixes and the explicit short line. No-wrap deliberately clips ink; Cairo may
omit glyphs wholly outside its clip from PDF text, so full hidden no-wrap text is
asserted in the canonical model instead of falsely promised in extracted PDF.
No engine internals or live Word process is involved.
