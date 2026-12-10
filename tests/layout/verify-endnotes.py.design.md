# Independent endnote PDF proof

The synthetic layout executable writes endnotes.pdf and full-page retained Cairo
PPMs. This probe uses pypdf for page count/ToUnicode/embedded font checks and Poppler
for independent UTF-8 extraction and 96-DPI page PNGs. Reference/prefix Roman labels
and note bodies must appear exactly once per intended occurrence and in source
reading order. No literal U+FFFC may enter PDF text.

Every page compares ink bounding boxes within three pixels and bidirectional ink
coverage after a three-pixel neighborhood allowance. More than 3% unmatched ink
rejects. The isolated output directory owns all artifacts/report data; no user
files or Word automation are read. This is cross-renderer consistency, not a Word
fidelity, custom-separator or performance qualification.

The --footnotes mode reads footnotes.pdf and checks decimal references/prefixes,
ordered note starts and all 180 occurrences of each retained/footnote/words token.
Main text can interleave between footer continuations in physical PDF reading
order, so a phrase spanning a page boundary is not a valid token-loss oracle.
Both modes retain identical font, ToUnicode, raster and ink-tolerance checks.
