# Transitional formatting names and host font adapter

Includes the public writer formatting API and forwards existing typelior names
with using declarations. These are the same types/functions, not wrappers with
a second formatting policy. Source clients need no mass rename during UI migration;
CMake links fltk-writer::formatting. The host alone still exposes its font catalog
adapter and three bundled family names. Public command/query contracts are at
[writer formatting](../../fltk-writer/include/fltk_writer/formatting.h.design.md).
