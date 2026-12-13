# Application font catalog adapter

Reusable paragraph targeting/query/patch/preset/indent and point conversion moved
to fltk-writer::formatting in writer 0.24.1. This file only implements font_families:
paginated builds borrow the existing application FontCatalog; diagnostic builds
return the three deterministic bundled family names. No document mutation, font
loading, filesystem operation or new cache is performed here. The catalog owns
the returned vector. Presentation/font-service extraction remains later work.
See [writer implementation](../../fltk-writer/src/formatting.cpp.design.md).
