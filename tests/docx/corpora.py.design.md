# corpora.py

## Responsibility

Run the actual DOCX importer over the pinned external fixtures admitted by `tests/corpora`, and document which strict limitations they expose.

## Structure and internal flow

The script loads the fixture qualifier, verifies cache bytes by size and SHA-256, then per case expects strict import to fail with the specific unsupported code (floating table, negative table indent). The autofit-only fixture `tablePreferredWidth` now imports strictly with an INFO autofit notice. Explicit lossy import converts the supported part; the result must export and strictly re-import. Output table counts and selected values (preferred width, cell margins) are compared with expectations.

## API, ownership and failure behavior

Arguments: executable, fixture cache and a private output folder. Missing or modified cache data fails; nothing is downloaded. The suite is only registered when TYPELIOR_DOCX_CORPUS_DIR is set.

## Relationships and qualification

Uses `run` from packages.py and fixture rules from `tests/corpora`. A pass shows a documented limitation and converted-model roundtrip. It is not a compatibility score or Word-rendering claim.

tablePreferredWidth now expects table-percent-compatibility refusal in strict mode: its legacy percentage semantics are not modern measurement. Autofit alone remains informational. Approved conversion writes mode 15 and the second import is strict. Pinned upstream bytes/hashes are unchanged.
