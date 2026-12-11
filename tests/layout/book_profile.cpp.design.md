# book_profile.cpp design

Headless synthetic Windows model/layout qualification using the independent book
OPC fixture. It asserts exactly five physical pages, first-page empty footer,
per-section page fields including restart at ten, one nonrepeated editable frame
and the original rotated image. Body and page-story source identities share normal
hit geometry. FontCatalog uses explicit job resources, not preferences or Word.

Split/Undo moves section ownership correctly; footer Select All/replacement stays
local and Undo restores its field. Conditional recovery is exact. Two strict DOCX
saves compare source-order ink and retained physical geometry independently of IDs.
The output PDF stays in the test build directory. This small contract does not
establish full book performance, generic float wrapping or Word raster equality.
