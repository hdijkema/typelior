# Real-font paragraph spacing geometry/output

The executable receives an explicit pinned Liberation Serif face and output folder,
then owns fonts, synthetic documents and PageRenderer output. Six cases compare
actual line boxes and baseline distance with declared multiple/minimum/exact rules,
selection heights and hit positions. Exact ink must stay inside its vertical band.
Separate cases check increased page counts and exact row heights in a table cell.

Each case writes a production PDF/raster and a declared baseline expectation to
spacing.json. The spacing_pdf CTest fixture orders the independent verifier after
these artifacts exist. No OS font discovery or user document is involved. These
are canonical rules, not Word metric or large-book performance qualification.
