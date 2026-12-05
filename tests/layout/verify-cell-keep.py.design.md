# verify-cell-keep.py design

Independent pypdf extraction verifies the different linked/unlinked page
assignments, all numbered source lines once, header reservation, complete chain
groups, two-line successor tails and preserved kept paragraphs. It consumes only
the owned artifacts from cell_keep.cpp and does not reproduce the layout algorithm.

See engine TABLE-ROW-CONTINUATIONS.md and writer ADR 083 for behavior and limits.
