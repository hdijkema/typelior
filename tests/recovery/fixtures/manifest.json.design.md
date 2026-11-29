# Compatibility fixture provenance

Identifies the exact synthetic pre-extraction binaries/commits, canonical payload
length/hash and SQLite file hash. The read-only migration test compares actual
re-encoded bytes with the payload; it does not accept a new generated expectation.
No production file or clinical key was copied. Intentional schema evolution must
retain an explicit old-reader/preservation contract rather than overwrite this input.

The distribution copy changes only SQLite's journal header to DELETE mode for
read-only test packaging. Record both the captured database hash and distribution
hash; the canonical payload hash remains exactly the pre-extraction value.
