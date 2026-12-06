# Shared-grid cell width calculation

Pure host conversion between a Cell property request and existing canonical
column widths. Inputs are a validated table, resolved positive widths, owned
selected story IDs, a positive requested width in twips and percent-operation
flag. Return is a private validated vector; source/model/history are untouched.

Resolve owners to column intervals, sort/deduplicate equal intervals, reject
unequal overlaps, then scale each distinct selected interval proportionally.
Cumulative rounding preserves exact requested totals. Physical edits leave
uncovered columns fixed. Percent operations retain total table extent and scale
uncovered columns to the remainder; a full selection permits only rounding-sized
residual assigned to its final span. Canonical validate_table_widths rejects
nonpositive/unusable text widths and bounded-total violations.

The dialog owns cm/percent UI conversion and commits with existing Edit methods.
No per-cell width field or independent row grid is introduced. Errors propagate
to the editable modal draft. tests/layout/cell_widths.cpp proves ordinary/merged,
percent, deduplication, conservation, invalid requests and source immutability.
