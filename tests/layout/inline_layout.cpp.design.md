# Immediate inline layout qualification

Installed headless SDK consumer with explicit pinned-font input and memory-only
synthetic documents. Repeated insertion and deletion force actual line-count
growth/shrinkage above ordinary and table tails while a following explicit page
break pins the next page. Every key must publish synchronously and match the
public cold paginator in source, glyph, caret, page, cell/row/border geometry.
Structural changes, font generations and history exercise general worker fallbacks.
No host preferences, private files, native input or clipboard are used.

The same fixtures also run without the explicit page break, with enough ordinary
paragraphs to force natural page transitions and suffix convergence. Four profiles
exercise 520 individual grow/shrink edits; every result is independently cold-compared.
