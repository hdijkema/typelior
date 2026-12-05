# Design: row_heights.cpp

## Row heights (2026-12-04)

Synthetic core-only tests cover auto/no-op/reset, mixed/shared view history, invalid input/import rollback, inserted/deleted row inheritance, split/join and height-conserving refinement, tiny invalid subdivisions and nested independence.

## Simple row continuation increment (2026-12-05)

Adds split permission no-op/Undo/Redo plus existing full-value row inheritance/refinement/split/join assertions.

See engine docs/TABLE-ROW-CONTINUATIONS.md and writer ADR 082 for contracts and limitations.
