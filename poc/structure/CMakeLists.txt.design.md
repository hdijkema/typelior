# Standalone structural schema experiment

The one executable consumes the installed public writer core and utf8proc. It
does not build a second editor, require FLTK/Word or add a production API. CTest
checks candidate topology/anchor constraints and expected invalid-graph rejection.
All content is synthetic and remains in memory. Setup uses explicit installed
prefixes; normal builds do not download dependencies. See main.cpp.design.md for
the crucial finding about shared snapshot/history authority.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
