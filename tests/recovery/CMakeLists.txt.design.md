# Independent host recovery test build

Consume installed writer core unless the parent already provides that target.
Reuse Recovery.cmake for the exact SQLite/codec implementation. Build one synthetic
recovery executable with explicit build artifact directory and a finite timeout.
The parent application includes the same scenario; standalone configuration proves
that the storage adapter does not need FLTK/layout/Cairo or source-tree aliases.
