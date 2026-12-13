# Strict offline Word-target campaign

`campaign()` loads the pinned inventory and Word receipts through the shared
manifest/hash guards. `evaluate()` owns one output directory and two derived
DOCX files; originals are read-only and rehashed afterwards. Sequential headless
`inspect`/`compare` calls use strict conversion only, with bounded output and a
20-second timeout per process. Any failed stage yields a real failing target,
not an expected unsupported pass. Process exceptions also fail the test.

`body_text()` traverses logical main-story paragraphs including nested tables,
skipping drawing/textbox stories. Explicit tab/break elements map to TAB/LF/FF;
text remains exact. `text_digest()` hashes compact UTF-8 JSON. Four Word receipts
bind this comparison to exact source hashes. A mismatch fails after the native
model roundtrips. Per-case and aggregate JSON report pipeline gaps separately
from unqualified full Word parity. No Word execution, macro execution, network,
user files, persistence store or GUI occurs here.

The CLI accepts explicit manifest/cache/consumer/output paths and an optional
known case ID. Output cannot be inside the input cache; safe case identities keep
derivatives under their owner directory. CTest uses distinct result filenames
for independent case runs. `contracts.py` verifies failure and stale-reference
behavior. Full Word semantics/layout/editing are deliberately not inferred from
the comparator; expanding those assertions is tracked in the shared roadmap.
