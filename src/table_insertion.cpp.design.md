# table_insertion.cpp design

Construct translated/themed reusable picker; reject stale popup snapshot. Numeric dialog accepts 1..64 integral dimensions; Cancel/error retains source. Both routes use one private-layout preflight and canonical writer insertion.

See component docs/MODULES.md or docs/DEVELOPMENT.md and the public API for ownership, limits and qualification.

The picker records only the source revision, avoiding retention of a closed popup
Document snapshot. Final native callbacks compare that revision before insertion.
