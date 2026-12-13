# structured.py design

Independent standard-library OPC fixture with relocated document/styles/header
parts, three continuous sections, different vertical margins, local text/dropdown
controls, a control-wrapped cell, conditional table appearance, a spanning TOC and
a PAGEREF targeting a block-ended bookmark. Caches deliberately contain an incorrect
page number. No private source text, image, path or Word dependency is used.

Independent ElementTree/ZIP inspection checks three strict save generations,
control metadata/choices, explicit removal of external bindings, complete table
ownership, standard field delimiters, section references and no header duplication.
Malformed references, unclosed indexes and genuinely omitted cells must fail.
The same generated fixture supplies native/model qualification through CTest.



The narrow date cell, conditional font/fill/banding and direct fill override use independent data and unique Word metadata IDs. Three strict generations retain four local controls, complete cell coverage and the original standard index/reference structure.

A relative PAGEREF switch is a negative admission case: its output cannot be projected as an ordinary decimal page number. Source and installed converters run the same independent fixture.

Significant spaces adjoining generated PAGE/NUMPAGES/PAGEREF fields are explicitly
marked xml:space="preserve" in the synthetic source. Expected visible text and
geometry assertions remain unchanged; they now use the same text interpretation
as the independently captured Word whitespace case.
