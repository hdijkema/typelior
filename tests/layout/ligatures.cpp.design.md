# Installed OpenType/layout qualification

The generated renamed font discriminates all sixteen combinations: four distinct
pairs reduce glyph count exactly for their enabled liga/clig/hlig/dlig bits.
Tracking still suppresses optional ligatures, retaining the existing spacing policy.
An unchanged production font without Latin liga/clig proves that enabling absent
features does not manufacture substitutions. Combining grapheme boundaries remain.

A synthetic document tests actual line wrapping, logical internal caret stops,
hit paragraph ownership and source-range selection boxes. Strict DOCX reimport
must retain line boundaries/widths/baselines and page count. The ordinary Cairo
pipeline writes ligatures.pdf for independent text/font and visual review. Fonts,
input and output are explicit arguments; no private document or OS font is used.
