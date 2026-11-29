# Candidate story/object topology over real core snapshots

This isolated study stores structural IDs/roles/geometry only. All text and anchor
values come from actual immutable writer paragraphs/bookmarks. Graph is research
metadata, explicitly not an application sidecar or a proposed exported engine API.
Story partitions associate body, table cells, box content and notes with paragraph
IDs; objects reference story owners and revisioned bookmark anchors.

Graph::validate checks a complete one-story-per-paragraph partition, unique IDs,
owner/child role consistency, table dimensions/cell count, positive object size,
valid anchors and same-story bookmark endpoints. Ownership traversal rejects
recursive object/story containment. Text-box flow must be one connected acyclic
chain over a single content story; it cannot merge unrelated content or clone text
per frame. Geometry/wrap/z-order are authored inputs, not layout output.

probe exercises table cells, floating image/frame anchors, linked frames, a note,
a review-like range and PAGE evaluation in separate frame occurrences. Real core
edits/undo move and restore anchors. Negative cases cover flow cycles, duplicate
paragraph ownership and invalid table dimensions. The final negative probe extends
a cell's topology/text, then undoes only the core text: validation correctly fails.
That demonstrates why production topology MUST be part of DocumentState/history.

The accepted result is a storage/ownership decision, not implemented text boxes,
table editing, notes, wrapping, overflow, spans or automatic layout. Stage 3 must
integrate typed ordered story blocks into the canonical snapshot before rich-object
layout; neither a parallel app text model nor flattened sentinel paragraphs is
acceptable. No source from another engine is translated or copied by this probe.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
