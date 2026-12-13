# Word-target harness guards

Temporary synthetic bytes and injected subprocess outcomes exercise the real
`evaluate()` boundary without a DOCX engine, Word, network or user files.
Word-accepted reject/unsupported/crash/timeout outcomes must all fail; import-only
success cannot conceal export failure. A stale input hash in a Word receipt
rejects, as does derivative output inside the input cache. Assertions fail the
process; the final PASS covers harness contracts only, never document fidelity.
The host and separate corpus CMake suites run this small contract directly.

A self-consistent synthetic native roundtrip still fails when Word's text digest
differs. Missing output cannot reuse stale derived bytes. These checks complement
return-code guards and run entirely in private temporary storage.
