# book.py design

Builds an independent OPC fixture with unrelated part names and prefixes. It
combines three body sections, explicit empty/numbered footer variants, page restart,
hard inline breaks, a legacy VML text rectangle and a rotated RGBA image. The existing standard-library PNG helper
creates only synthetic pixels in memory. No private source or network is accessed.

Fixture mode writes one explicit output directory for the C++ layout/model test.
Qualification mode invokes the strict installed DOCX CLI, independently checks
standard XML/relationships through two saves and rejects a missing footer target.
It checks semantic structure rather than C++ IDs or opaque source ZIP bytes.

Significant spaces adjoining generated PAGE/NUMPAGES/PAGEREF fields are explicitly
marked xml:space="preserve" in the synthetic source. Expected visible text and
geometry assertions remain unchanged; they now use the same text interpretation
as the independently captured Word whitespace case.
