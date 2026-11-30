# Pinned ribbon artwork provenance

The manifest identifies upstream project, exact commit, license and a named file
map. Each entry contains its original repository path and SHA256 of unmodified
local SVG bytes. Identifiers become generated C++ constants; add/update them only
with matching artwork/license review and intentional hash changes. The one-time
provisioning uses the pinned raw source revision; no fetch is part of CMake/use.
The adjacent README/license/notice establish attribution. Runtime foreground
recoloring does not rewrite these assets. Configure rejects altered/missing files.
These are unmodified external assets, documented as one resource module.
