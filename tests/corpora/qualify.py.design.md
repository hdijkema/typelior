# Offline fixture qualification

manifest validates the narrow stage, unique safe names and bounded identities.
checked_bytes resolves only in-cache files and verifies exact size/SHA256.
qualify reads an in-memory ZIP without extraction; it bounds parts/expanded size,
rejects duplicates/unsafe names/macros, checks CRC/main-part relationships and
compares selected namespaced XML properties with manifest expectations.

CLI accepts explicit manifest/cache/case; missing/invalid data returns nonzero.
Only standard-library file/ZIP/XML operations are used. No network, Word, engine
importer, XSD schema validation or external relationship traversal is performed.
Case success is labelled fixture qualification and never a compatibility score.
