# Corpus failure contracts

Use one hash-verified upstream fixture to test deliberate semantic mismatch.
A private temporary directory then exercises same-length corrupted bytes and an
outside-cache path pointing only to another owned temporary file. A modified
manifest with traversal is independently rejected. Original cache/upstream files
are never changed. Expected ValueError outcomes count only when actually raised.

The four rejection cases qualify test-data integrity/isolation, not DOCX import
or rendering. TemporaryDirectory owns and cleans only its newly created scope.
