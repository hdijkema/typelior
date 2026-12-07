# Word cell-option probe generator

Generate eight named synthetic DOCX inputs by reusing the existing standard-library
package generator. Pin table/grid physical width, table/cell margins, font request,
line pitch, source text and explicit LF. Cases pair ordinary/fit short/long text,
strict noWrap and inherited/explicit margins. Fixed ZIP metadata makes input hashes
repeatable. Outputs stay in the supplied test-owned directory. This is reference
instrumentation, not a production document importer/exporter. The bounded Word
worker refuses existing Word sessions and preserves read-only input hashes.

Each final package contains exactly one table and an empty trailing body
paragraph. The base generator's source paragraph is removed, so duplicate ordinary
body text cannot contaminate the table-only PDF observations.
