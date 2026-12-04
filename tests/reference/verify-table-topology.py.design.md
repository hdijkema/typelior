# verify-table-topology.py design

Read actual Word resaved XML/PDF and manifest, requiring the source hash, observed empty separator and real split/join operations, expected rows/grids and one occurrence of every label. Compare engine split/join PDF output to that observed baseline. Optional record requires a real capture. Offline mode uses the checked-in versioned baseline, not a fabricated Word result. This is one bounded horizontal-span case, not full Word pixel/pagination/DOCX parity.

Word may normalize unused grid boundaries after split. Record the observed
normalized grids and compare actual first-row physical cell widths, owner count,
rows, labels and the original joined grid. Engine topology.json retains the
canonical logical grid deliberately; equivalence is geometric/content, not identical
internal grids. The offline CTest uses the actual checked-in baseline.
