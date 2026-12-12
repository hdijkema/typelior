# headers.cpp design

Standalone installed-SDK contract using a bundled explicit font. Creates immutable RGBA corner pixels and a repeating header, tests source atom deletion/Undo and local Select All, conditional recovery byte stability, two strict DOCX cycles, decoded pixel/metadata retention, each-page header/image geometry, native hit-test ownership, raster/PDF export and center/right tab field positions. It never loads private data or application preferences.


Raster assertions sample red/green/blue corners and transparent paper, not merely nonempty output. A tall-header/long-footnote fixture verifies footer continuation never enters the repeated header; a short header-free page preserves the historical latent distance behavior.

## Shared picture PDF resources

Three inline placements on one page share one admitted immutable pixel resource. Two exports through the same renderer independently inspect Cairo PDF resource dictionaries for duplicate XObject keys. The fixture checks that the renderer preserves all placements without producing ambiguous repeated names, including cache reuse on a second export. Pixel/color/alpha assertions above remain independent raster controls.
