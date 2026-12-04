# Offline pinned SVG compilation

Reads resources/icons/manifest.json, iterates its named SVG files and verifies every
SHA256 before generating a private ribbon-icon-data.h with static markup strings.
Absolute configure dependencies track SVG/manifest edits. The normal build uses
local bytes only, without Python, a package manager, SVG tooling or downloads.

resources/icons retains original upstream files, revision, paths, license and
notice. Generated output is ignored and needs no maintained sidecar. The maintained
ribbon_icons.h adapter recolors the foreground at runtime; SvgButton owns rendering,
DPI and disabled/selected image refresh. These application assets add no generic
ribbon dependency or document model field. A hash mismatch fails configuration.

.gitattributes disables line-ending conversion for pinned external SVG/license/notice
bytes. Actual Git index blobs and a separate Windows checkout-index copy retain all
fourteen upstream SVG hashes. This is resource reproducibility qualification, not
a clean-machine distribution test.

## Word reference refinement (2026-12-04)

The manifest now includes both unchanged pinned Fluent assets and original local MIT table artwork. Both are hash-checked and embedded offline; generated comments no longer incorrectly attribute every geometry to Fluent. Per-entry origin/license identifies local sources. No normal build fetch or new image dependency.
