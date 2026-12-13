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

## Word-target manifest reuse
The loader also admits word-compatibility-target inventories for shared pinned
fetch/hash checks. The old qualification CLI explicitly refuses that stage:
new imports must execute campaign.py, where rejects are failures. This prevents
the narrower three-file package checker from greenwashing compatibility targets.
