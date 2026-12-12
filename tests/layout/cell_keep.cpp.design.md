# cell_keep.cpp design

Synthetic fixed-metric fixtures distinguish linked/unlinked heading starts,
header reservation, fitting chains, a long paragraph's widow tail, impossible
keep-lines/link combinations and hundreds of linked paragraphs. Source IDs, line
conservation, complete line geometry, unchanged snapshots and Undo are checked.
The fixture writes independent searchable PDF artifacts and reports bounded-run
timing without a machine-specific performance threshold. No user/Word state is used.

See engine TABLE-ROW-CONTINUATIONS.md and writer ADR 083 for behavior and limits.

A paragraph-gap case verifies measured before/after spacing across a continuation;
link reservation neither discards nor repeats those authored gaps.


## Word paragraph-distance correction

The linked-heading fixture retains 100-twip after and 100-twip before amounts. Its following baseline now advances by one 200-twip line plus their 100-twip maximum (300), rather than the historical additive 400. Canonical source amounts, keep preference, page reservations and searchable PDF text remain checked.
