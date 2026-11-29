# Installed shaping package qualification

This independent headless CMake project requests fltk-writer COMPONENTS shaping.
It links only the public exported target, so missing transitive HB/core/Unicode
requirements fail normally rather than being masked by source-tree include paths.
It never discovers FLTK or Cairo and does not download fonts/dependencies.

The explicit font path and SHA256 must match at configure time. A missing/wrong
font fails instead of silently skipping geometry checks. The executable receives
that file as an argument; the CTest has a 20-second timeout. Windows/MSVC is the
current qualified toolchain; portability remains a separate release task.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
