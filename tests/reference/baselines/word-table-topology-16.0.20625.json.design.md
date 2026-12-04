# Word table topology baseline design

Observed 2026-12-04 with Word 16.0.20625 through the existing isolated bounded
pywin32 runner. Source/PDF hashes pin two generated synthetic documents. Actual
Table.Split before row 3 creates two tables with rows [2,1] and one empty parent
paragraph; deleting only that separator joins to three rows. Seven unique content
owners retain every label once. First-row physical widths are checked in both
Word and current engine PDF/layout fixtures.

Word normalizes the split upper table grid from [1000,2000,3000] to [3000,3000]
because its two upper rows both merge the first columns. The engine deliberately
retains original logical columns/widths, preserving identity and join compatibility.
The physical widths match; the baseline records Word's normalized grids rather
than pretending canonical grid representations are identical. Joining restores
Word's original three-column grid.

verify-table-topology.py regenerates the source hash, compares engine topology/
physical widths and PDF text against this observed value. Recording requires an
actual capture. This is one horizontal-span case, not full pixel/row-height/
pagination parity or an application DOCX import/export qualification. Earlier
vertical-span COM failures are explicitly not passed evidence; model tests cover
clean splits around vertical spans independently. No user documents are used.
