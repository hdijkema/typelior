# Reviewed rotated peer-frame Word observations

Seven owned production-engine DOCX inputs were opened read-only by the existing
isolated bounded Word runner, saved to separate Word DOCX outputs and exported to
PDF with Word 16.0.20625. Source/PDF hashes and the capture version/time are retained.
No user document, active Word session, macro or cloud service was used.

Each record retains actual searchable quarter-turn column text/origins, native
column text/origins, subset font names and explicit Word-minus-native origin
deltas in twips. Short/long/LF/multiple paragraphs, both rotations, nested ownership
and a narrow rotated cell with a tall peer are covered. All column breaks agree.
The paired PDF contact sheet was visually inspected. Font names and matched
breaks do not establish exact font-byte, border, outer-row or general page parity.

The offline verifier checks source hashes, actual native PDF column content and
unchanged measured deltas. A new measured baseline must be generated separately
through --capture and reviewed; normal CTest never rewrites this metadata.

compact_auto_control records the separate short auto-row observation captured
2026-12-08 with the same Word build. Its original owned input and PDF hashes were
checked against local retained artifacts. It retains actual Word text/origins,
font names and the 300-twip inline clip extent. The offline check qualifies the
five columns and matching source bytes, not outer-border/origin equivalence.
The input has no external content, fonts or user data embedded.

Compact metadata also retains native columns/fonts and measured origin deltas.
Its verifier requires those explicitly recorded differences to stay unchanged;
this does not redefine the remaining differences as Word equivalence.
