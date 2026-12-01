# Independent actual-font PDF evidence

This optional developer proof consumes system.cpp's explicit output directory.
pypdf independently checks four distinct embedded faces, ToUnicode, retained café
text and transformed 12/14/16/18-point sizes. Token-boundary matching distinguishes
Italic from BoldItalic. Poppler renders PDF at 96 dpi; Pillow compares it against
production RGB output with mean channel error below 3/255. The variable-font proof
runs only when the producer report confirms coverage.

Dependencies are developer tools, not app/runtime or normal-build downloads:
pypdf, Pillow and pdftoppm. The script writes reference PNGs next to the explicit
proof artifacts and fails assertions on mismatches. It does not open Word or user
data. Pixel agreement is bounded evidence, not typographic/Word/platform parity.
