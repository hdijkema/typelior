# Nested oversized-row layout qualification

This host-owned executable builds synthetic canonical documents and consumes only
the installed engine renderer API. It does not expose a test-only pagination API.
`fixture` creates two/three table levels, explicit all-level split permission,
nondefault inherited margins, original headers and UTF-8 lines. Child and parent
vertical-span profiles exercise the same existing span planner. `check` verifies
body/ancestor bounds, header membership, each non-LF byte exactly once, innermost
source hits, selection coverage and logical row-height queries.

Main exports four owned PDFs and one direct raster, tests source edit/Undo against
identical continuation cells, rejects child opt-out/exact/oversized-header cases
without source mutation, observes cancellation and runs a 600-line nested span
case. Input is a pinned font and explicit output directory; failures throw and
return nonzero. No user files, OS clipboard, recovery or GUI are involved.

The fixture proves bounded native source/geometry behavior, not optimal page
packing, exact Word fonts, production DOCX exchange or physical input stress.
Independent PDF verification is in verify-nested-row-fragments.py; Word policy
observations remain a separate source-hashed reference gate.

The first prepared child also receives the actual remaining outer-page capacity. A regression requires feasible two-level text to start on that first page instead of being postponed solely because the child was budgeted for a fresh page. Deeper widow/keep constraints and later partial-page packing remain conservative.
