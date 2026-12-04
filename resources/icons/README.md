# Ribbon SVG assets

A pinned subset of unmodified regular 20/24-pixel assets from
[Microsoft Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons),
pinned to revision `a3de63245b4fa49c30e20d9838593a105affe774`.
[manifest.json](manifest.json) records exact upstream paths and SHA256 hashes;
[LICENSE](LICENSE) and [NOTICE](NOTICE) are retained verbatim. These are the MIT
open-source system icons, not copied proprietary Microsoft Office artwork.

cmake/embed-icons.cmake verifies local files and embeds static SVG strings. No
normal-build/runtime download is used. ribbon_icons.h changes only the #212121
foreground in runtime copies for light/dark contrast. Original checked-in artwork
remains unchanged. SvgButton performs DPI-aware rasterization and owns active/
disabled images. Actual light/dark/narrow/panel captures qualify this application
subset. No document appearance or font selection is derived from icon assets.

.gitattributes disables line-ending conversion for pinned external SVG/license/notice
bytes. Actual Git index blobs and a separate Windows checkout-index copy retain all
the upstream SVG hashes. This is resource reproducibility qualification, not
a clean-machine distribution test.

## Table layout ribbon

Twelve additional unmodified assets at the same pinned revision cover selection,
properties, insertion/deletion, merge/split/join and column sizing. Table Split is
available at 20px upstream; the remaining additions use 24px sources. Runtime
SvgButton scaling supplies logical 18/26/28px controls. Shared row/column insertion
icons identify the axis; the adjacent Row above/Row below/Column left/Column right
captions specify the direction. No local icon variants or proprietary Office art.
