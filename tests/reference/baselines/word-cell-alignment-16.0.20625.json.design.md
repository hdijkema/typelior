# Reviewed Word cell-alignment observations

Four generated inputs were opened in a new bounded test-owned Word 16.0.20625
instance, macros disabled, no existing Word session. Source/PDF hashes identify
this capture. Independent pypdf extraction places each short marker once on page
zero: center higher than bottom. Page-zero row/span bottom captures were visually
reviewed. This supports per-physical-fragment alignment, not global logical-cell
relocation. Requested fonts, automatic row-height interpretation and exact page
breaks are separate interoperability work; do not infer pixel/typographic parity.
Original artifacts remain under build/word-cell-alignment-reference. The offline
layout verifier regenerates inputs and checks hashes without starting Word.
