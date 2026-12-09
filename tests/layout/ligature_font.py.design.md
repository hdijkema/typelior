# Renamed synthetic GSUB fixture

This explicit test-only tool reads the already pinned SIL-OFL Liberation font into
memory, retains copyright/license records and replaces reserved family/PostScript
names with Typelior Ligature Fixture. It installs four deterministic independent
liga/clig/hlig/dlig substitutions. Historical/discretionary routes use copied
outlines with unique glyph IDs to avoid artificial PDF ToUnicode ambiguity.
The original font hash is checked unchanged. Output font/hash metadata live only
in the isolated build directory, never in the app or source distribution.

FontTools/feaLib are reused rather than constructing a font binary or GSUB parser.
The optional installed-layout verification Python must provide fontTools in addition
to the existing Pillow/pypdf/Poppler tools. No normal configure/build downloads it.
The fixture measures feature routing, not real type design or Word's rendering.
