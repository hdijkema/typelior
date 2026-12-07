# Deterministic nested-row Word probes

Generate two/three-level synthetic OOXML tables using the existing standard-
library fixture package generator, fixed ZIP timestamps and explicit widths,
margins, header heights and source lines. Child rows omit cantSplit so Word may
continue them. Each cell has paragraph structure, including the trailing
paragraph required after a nested table. No production document exporter is added.

The public script/function takes an explicit destination and writes only its
known cases.json and DOCX probes. Repeated generation is byte reproducible; the
offline verifier checks hashes against the reviewed observation. No Word, user
document or network is accessed. Required Word trailing paragraphs and font
metrics mean this is a source/header-policy probe, not exact packing parity.
