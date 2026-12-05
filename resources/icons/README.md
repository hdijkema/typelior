# Ribbon SVG assets

The upstream portion is a pinned subset of unmodified regular 20/24-pixel assets from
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
captions specify the direction. This initial subset has no modified upstream variants or proprietary Office art.

## Original Word-reference table commands

The layout_* assets are original drawings by Hans Dijkema, Copyright 2026, under
MIT ([LOCAL-LICENSE](LOCAL-LICENSE)). They are not extracted/copied Office SVGs.
They use thin square grids, directional insertion arrows, blue structural accents
and a red deletion cross, with 16px small-command and 24px large-command viewBoxes.
The existing Fluent sources remain unchanged. The manifest marks each local source
and its hash, and each drawing has an adjacent design document. Runtime theme
copies adapt foreground/accent/paper tokens; normal builds remain fully offline.

## Cell vertical alignment

Three original MIT `cell_align_top/middle/bottom` assets add a fixed cell frame
and blue text strokes at the three positions. These use the existing theme tokens
and SvgButton scaling. The offline set now has 52 assets (36 pinned Fluent and
16 original drawings), with manifest hashes and individual design documents.

## Row height action

Original MIT `row_height.svg` depicts a row grid and vertical size arrow. The
offline set now has 55 assets (36 pinned Fluent, 19 original), each hash validated
at configuration. Standard theme tokens and SvgButton scaling are reused.

`table_appearance.svg` identifies borders/fill, and `layout_distribute_rows.svg`
identifies vertical distribution. Both are original MIT paths, with exact manifest
hashes and the existing shared theme/DPI/disabled SvgButton treatment.

## Repeated header action

Original MIT `repeat_header.svg` shows blue leading rows on two pages. It adds no
Office artwork or runtime dependency. The offline set now has 56 assets: 36 pinned
Fluent sources and 20 original drawings, all hash validated.
