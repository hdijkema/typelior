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

## Synthesized styles and italic geometry

verify_text also checks the forced fallback PDF and actual Century PDF if present.
Point size is perpendicular em height (determinant divided by baseline length),
not the length of a sheared Y vector. The forced fixture must have the defined
positive 0x0366A/65536 PDF shear for italic/bold-italic and zero otherwise. Both
fallback raster comparisons have a stricter <1/255 mean channel error. This catches
the reversed FT-oblique PDF subset found during visual QA. Actual final errors:
0.635/255 for pinned fallback and 0.679/255 for Century; Unicode/embedding/sizes
remain independently checked. Real-face/variable tests keep their <3/255 bound.
