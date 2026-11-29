# Bookmark, cross-reference and page-field workflow scenarios

bookmarks_and_fields creates a chapter bookmark and REF/PAGEREF/PAGE/NUMPAGES in a
single document transaction. It verifies logical attachment through prefix edits,
cross-paragraph split/join, deletion collapse and exact undo. Frozen snapshots keep
their old metadata. Same-name bookmark replacement must not rebind a stable target.

Synthetic FieldLayout values test total physical count versus section display
numbering, repeated evaluation with another occurrence, missing page mapping,
invalid/duplicate page context and stale revision rejection even after undo.
Evaluation must not modify content, history or revision. The test does not paginate.

validation_and_atomicity checks duplicate labels, unknown targets, disallowed page
targets, grouped rollback, aborted-ID non-reuse, removal and restoration through
undo. Fields are semantic anchored objects; no sentinel/generated text appears in
the authored paragraph. These are not yet full inline run/caret objects.

The executable consumes public core APIs and runs standalone without a display.
Core algorithm/unit contracts remain in writer; application semantic scenarios
belong here. There are no real documents, clocks, patient records or network calls.

Unicode/reversed-range scenarios test extraction across paragraphs without
corrupting UTF-8, invalid byte endpoint rejection and unknown affinity rejection.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
