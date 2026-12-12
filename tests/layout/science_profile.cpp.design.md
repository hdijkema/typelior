# Structured formulas and offline picture flow

The headless executable imports one explicitly supplied DOCX. Typelior owns file
IO, FontCatalog and checkpoint codec; Turjan owns all canonical AST, shaping,
flow and rendering. Output stays in the supplied test folder.

qualify checks canonical formula nodes, an inert pixel-free linked image, exact
recovery and three strict generations. same compares physical formula/wrap line
geometry; flow checks complete source-byte coverage and picture exclusion. The
first-page raster is byte-compared across generations; a PDF is retained for
visual QA. set_math, Undo/Redo, atom deletion and edited recovery exercise history.
A long anchor paragraph crosses pages and must regain full-width source flow.

CTest uses the synthetic science fixture; the same read-only harness may be run
explicitly against ignored private input. Neither route touches preferences,
normal recovery, the OS clipboard, Word, external HTTP targets or the source file.
Native pointer/keyboard behavior is qualified separately by document_input.cpp.

Authored alternative family metadata must survive each generation and keep the original binding identity. A direct false hyphenation override must cancel inherited true after save; the original snapshot is restored before page-flow stress.
