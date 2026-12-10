# Independent DOCX note qualification

notes.py constructs synthetic OPC packages using Python zipfile/ElementTree,
independently of the engine writer. Main and note parts have unrelated paths,
namespace prefixes and IDs. Both kinds may use the same source ID without collision.
Fixtures cover styled leading markers, empty/multiple-paragraph notes, part-local
hyperlinks and bookmark IDs reused in different parts. No URL is fetched.

Two strict export/reopen cycles must preserve reference counts, note text order,
marker size/color/script, standard initial/continuation rules, content types and
part-scoped external relationships. Managed U+FFFC never becomes literal DOCX text.
Malformed IDs, targets, namespaces, relationships, selectors and booleans reject.
Custom marks/rules, missing markers and unreferenced note bodies remain explicit
unsupported outcomes. Each process has a timeout and all outputs are under the
explicit test folder; user documents, clipboard and Word are not accessed.
