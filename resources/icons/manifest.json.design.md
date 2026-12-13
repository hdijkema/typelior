# Pinned ribbon artwork provenance

The manifest identifies upstream project, exact commit, license and a named file
map. Each entry contains its original repository path and SHA256 of unmodified
local SVG bytes. Identifiers become generated C++ constants; add/update them only
with matching artwork/license review and intentional hash changes. The one-time
provisioning uses the pinned raw source revision; no fetch is part of CMake/use.
The adjacent README/license/notice establish attribution. Runtime foreground
recoloring does not rewrite these assets. Configure rejects altered/missing files.
These are unmodified external assets, documented as one resource module.

## Compact Font group and appearance

Font assets extend the same pinned upstream MIT revision. Every unmodified SVG is
hashed and embedded offline. Local swatch geometry changes runtime copies only.

## Table layout ribbon (2026-12-04)

Twelve additions reuse the pinned upstream revision and MIT notices. Each has an
exact upstream path and unmodified SVG hash; Table Split uses its available 20px
source, the others 24px. Build-time embedding/hash validation stays offline and
unchanged. Theme/DPI/disabled images remain owned by existing SvgButton bindings.

## Original table command family

Entries with origin=Typelior original are locally authored MIT SVGs, covered by
LOCAL-LICENSE; their path is project-relative rather than an upstream repository
path. They are maintained source with adjacent .svg.design.md documents. Existing
Fluent entries retain the upstream revision/path/license and unchanged bytes. All
entries, including originals, have exact SHA256 and are embedded offline.

## Vertical cell alignment (2026-12-04)

Three original MIT cell_align_* SVGs extend the existing offline validated source set. Each includes exact origin/hash and a neighboring design file; pinned Fluent assets remain unchanged.

## Row heights (2026-12-04)

Add one original MIT row-height icon and exact hash. Existing pinned Fluent and original SVG bytes remain unchanged.


## Sizing/appearance qualification

The sizing/appearance increment adds two original MIT icons, table_appearance and layout_distribute_rows. The total is 55 hash-pinned SVG assets (36 Fluent and 19 original).

## Repeated header increment (2026-12-05)

Adds hash-checked original MIT repeat_header.svg. Offline registry now contains 56 drawings: 36 Fluent and 20 originals.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

The direct table-design controls add two compact original MIT SVGs: table_borders
and table_shading. They have explicit local provenance and SHA-256 values computed
from their exact bytes. Existing .gitattributes preserves SVG bytes; no upstream
asset or license is rewritten and configure still validates every hash offline.
